#!/usr/bin/env python3
"""
Rosetta-OMNI-Codex v1.1 — Zero-Dependency Python Hardware Sluice Primitives
===========================================================================
Exact-integer Python twins (XOR == 0 with ISO C11 and SystemVerilog RTL) for:
  1. Orthogonal Moreau deadzone split & lossless reconstruction (0 extra sign bits)
  2. Palindromic 64-bit non-linear Feistel return-bus involution
  3. Discrete clock-coordinate & settling guard
  4. Non-erasing 64x256-bit finite boundary ring bank
  5. Division-free WHT8 & NTT8 over Fermat prime p = 65537
  6. Canonical 64-byte BIG_ENDIAN wire codec & SHA-256 five-pillar gate
"""

from __future__ import annotations

from dataclasses import dataclass, field
import hashlib
from typing import List, Sequence, Tuple

from engines.rosetta_omni_codex import (
    RAIL_MV_OPEN,
    RAIL_MV_REST,
    UINT64_MAX,
    VERDICT_HOLD,
    VERDICT_KILL,
    VERDICT_OPEN,
    VERDICT_TRAP,
    moreau_deadzone,
)

BOUNDARY_FRAME_BYTES: int = 32
BOUNDARY_FRAME_BITS: int = 256
BOUNDARY_RING_SLOTS: int = 64
BOUNDARY_MAX_BITS: int = 16384
WORM_RESIDUE_MAX_5B: int = 15

WHT8_MAX_TIME_MAG: int = 67_108_864
WHT8_MAX_FREQ_MAG: int = 536_870_912

NTT65537_MOD: int = 65537
NTT65537_INV_N8: int = 57345
BITREV8_LUT: Tuple[int, ...] = (0, 4, 2, 6, 1, 5, 3, 7)
NTT8_OMEGA_FWD: Tuple[int, ...] = (1, 16, 256, 4096)
NTT8_OMEGA_INV: Tuple[int, ...] = (1, 61441, 65281, 65521)

PILLAR_I_GATE_EVAL: int = 1
PILLAR_II_LEDGER_COMMIT: int = 2
PILLAR_III_TOPO_VERIFY: int = 3
PILLAR_IV_OT_INTERLOCK: int = 4
PILLAR_V_SWARM_COORD: int = 5

INTEGRITY_MIN_NUM: int = 999
INTEGRITY_EXACT_DEN: int = 1000
L01_CANONICAL_TOKEN: int = 0x5249534F525F4C31


# 1. Exact Moreau Deadzone Split & Lossless Reconstruction
def moreau_split3d(
    eps_raw: Sequence[int], care_c: int
) -> Tuple[Tuple[int, int, int], Tuple[int, int, int]]:
    d0 = moreau_deadzone(int(eps_raw[0]), care_c)
    d1 = moreau_deadzone(int(eps_raw[1]), care_c)
    d2 = moreau_deadzone(int(eps_raw[2]), care_c)
    r0 = int(eps_raw[0]) - d0
    r1 = int(eps_raw[1]) - d1
    r2 = int(eps_raw[2]) - d2
    return ((d0, d1, d2), (r0, r1, r2))


def moreau_reconstruct3d(
    phi_c: Sequence[int],
    xi: Sequence[int],
    u_act: Sequence[int],
    eps_damped: Sequence[int],
    eps_residue: Sequence[int],
) -> Tuple[Tuple[int, int, int], Tuple[int, int, int]]:
    e_rec = tuple(int(eps_damped[i]) + int(eps_residue[i]) for i in range(3))
    y_raw_rec = tuple(int(phi_c[i]) + int(eps_residue[i]) for i in range(3))
    x_rec = tuple(
        y_raw_rec[i] - int(xi[i]) - int(u_act[i]) - e_rec[i] for i in range(3)
    )
    return ((e_rec[0], e_rec[1], e_rec[2]), (x_rec[0], x_rec[1], x_rec[2]))


# 2. Palindromic 64-Bit Non-Linear Feistel Involution
def _rotl32(x: int, n: int) -> int:
    x &= 0xFFFFFFFF
    return ((x << n) | (x >> (32 - n))) & 0xFFFFFFFF


def _feistel_round_fn(r: int, key: int) -> int:
    v0 = (r ^ key) & 0xFFFFFFFF
    v1 = (_rotl32(v0, 7) + 0x9E3779B9) & 0xFFFFFFFF
    v2 = (v1 ^ _rotl32(v1, 13)) & 0xFFFFFFFF
    v3 = (v2 * 0x85EBCA6B) & 0xFFFFFFFF
    return (v3 ^ (v2 >> 16)) & 0xFFFFFFFF


def feistel64_involution(word: int, key32: int) -> int:
    word &= UINT64_MAX
    key32 &= 0xFFFFFFFF
    k1 = (key32 ^ 0xA5A55A5A) & 0xFFFFFFFF
    k2 = (_rotl32(key32, 11) ^ 0x3C3CC3C3) & 0xFFFFFFFF
    l_half = (word >> 32) & 0xFFFFFFFF
    r_half = word & 0xFFFFFFFF

    l_half ^= _feistel_round_fn(r_half, k1)
    l_half, r_half = r_half, l_half
    l_half ^= _feistel_round_fn(r_half, k2)
    l_half, r_half = r_half, l_half
    l_half ^= _feistel_round_fn(r_half, k1)
    return ((l_half & 0xFFFFFFFF) << 32) | (r_half & 0xFFFFFFFF)


def feistel64_return_bus_xor(orig_word: int, rx_bus_word: int, rx_key32: int) -> int:
    return feistel64_involution(rx_bus_word, rx_key32) ^ (orig_word & UINT64_MAX)


# 3. Discrete Clock-Coordinate & Settling Guard
@dataclass
class ClockCoordinateGuard:
    expected_n: int = 0
    n_star_limit: int = 100
    tau_hold_min: int = 4
    hold_cnt: int = 0
    coord_fault_latched: int = 0
    initialized: int = 1

    def step(
        self,
        incoming_n: int,
        candidate_valid: int,
        candidate_changed: int,
        commit_attempt: int,
    ) -> Tuple[int, int, int, int, int, int]:
        """Returns (current_n, hold_cnt, coord_fault, hold_violation, window_expired, cycle_window_ok)."""
        if self.initialized == 0 or self.coord_fault_latched != 0:
            self.coord_fault_latched = 1
            return (incoming_n, self.hold_cnt, 1, 0, 0, 0)
        if incoming_n != self.expected_n or self.expected_n == UINT64_MAX:
            self.coord_fault_latched = 1
            return (incoming_n, self.hold_cnt, 1, 0, 0, 0)

        self.expected_n += 1
        if candidate_valid == 0 or candidate_changed != 0:
            self.hold_cnt = 0
        elif self.hold_cnt < 0xFFFF:
            self.hold_cnt += 1

        win_open = 1 if incoming_n < self.n_star_limit else 0
        hold_ok = 1 if self.hold_cnt >= self.tau_hold_min else 0
        win_exp = 1 if win_open == 0 else 0
        hold_viol = 1 if (commit_attempt != 0 and win_open != 0 and hold_ok == 0) else 0
        win_ok = 1 if (candidate_valid != 0 and candidate_changed == 0 and win_open != 0 and hold_ok != 0) else 0
        return (incoming_n, self.hold_cnt, 0, hold_viol, win_exp, win_ok)


# 4. Non-Erasing 64x256-Bit Finite Boundary Ring Bank
def _pack_5bit_signed(r: int) -> int:
    clamped = max(-15, min(15, int(r)))
    return clamped & 0x1F


def pack_worm_frame256(
    eps_residue: Sequence[int],
    verdict: int,
    monotone_fuse: int,
    epoch_low: int,
    cycle_n: int,
    tau_return: int,
    l01_seal: int,
    prev_chain_tag64: int,
) -> Tuple[bytes, int]:
    header32 = (
        _pack_5bit_signed(eps_residue[0])
        | (_pack_5bit_signed(eps_residue[1]) << 5)
        | (_pack_5bit_signed(eps_residue[2]) << 10)
        | ((1 if monotone_fuse != 0 else 0) << 15)
        | ((verdict & 0xFF) << 16)
        | ((epoch_low & 0xFF) << 24)
    )
    prefix24 = (
        header32.to_bytes(4, "big")
        + (cycle_n & UINT64_MAX).to_bytes(8, "big")
        + (tau_return & 0xFFFFFFFF).to_bytes(4, "big")
        + (l01_seal & UINT64_MAX).to_bytes(8, "big")
    )
    hash_in = (prev_chain_tag64 & UINT64_MAX).to_bytes(8, "big") + prefix24
    digest = hashlib.sha256(hash_in).digest()
    tag64 = int.from_bytes(digest[:8], "big")
    return (prefix24 + digest[:8], tag64)


@dataclass
class FiniteBoundaryRing:
    slots: List[bytes] = field(default_factory=lambda: [b"\x00" * 32 for _ in range(BOUNDARY_RING_SLOTS)])
    wr_ptr: int = 0
    rd_ptr: int = 0
    used_slots: int = 0
    monotone_or_fuse: int = 0
    verdict: int = VERDICT_HOLD
    rail_mv: int = RAIL_MV_REST
    bits_used: int = 0
    total_committed_ever: int = 0
    total_archived_ever: int = 0
    chain_tag64: int = 0x524F534554544131

    def step(
        self,
        *,
        commit_req: int,
        zero_residual_ok: int,
        trinity_xor_ok: int,
        anomaly_trap_req: int,
        l01_drain_ack: int,
        l01_reset_fuse: int,
        l01_seal: int,
        cycle_n: int,
        tau_return: int,
        epoch_low: int,
        eps_residue: Sequence[int] = (0, 0, 0),
    ) -> int:
        if l01_drain_ack != 0:
            if l01_seal != L01_CANONICAL_TOKEN:
                self.monotone_or_fuse = 1
                self.verdict = VERDICT_KILL
                self.rail_mv = RAIL_MV_REST
                return self.verdict
            if self.used_slots > 0:
                self.rd_ptr = (self.rd_ptr + 1) & (BOUNDARY_RING_SLOTS - 1)
                self.used_slots -= 1
                self.bits_used = self.used_slots * BOUNDARY_FRAME_BITS
                self.total_archived_ever += 1

        if l01_reset_fuse != 0 and commit_req == 0:
            if l01_seal == L01_CANONICAL_TOKEN and self.used_slots < BOUNDARY_RING_SLOTS:
                self.monotone_or_fuse = 0
                self.verdict = VERDICT_HOLD
                self.rail_mv = RAIL_MV_REST
                return self.verdict
            self.monotone_or_fuse = 1
            self.verdict = VERDICT_KILL
            self.rail_mv = RAIL_MV_REST
            return self.verdict

        if self.monotone_or_fuse != 0:
            self.verdict = VERDICT_KILL
            self.rail_mv = RAIL_MV_REST
            return self.verdict

        if commit_req != 0:
            if self.used_slots >= BOUNDARY_RING_SLOTS:
                self.monotone_or_fuse = 1
                self.verdict = VERDICT_KILL
                self.rail_mv = RAIL_MV_REST
                return self.verdict
            if anomaly_trap_req != 0:
                self.verdict = VERDICT_TRAP
                self.rail_mv = RAIL_MV_REST
                return self.verdict
            if zero_residual_ok == 0 or trinity_xor_ok == 0 or l01_seal == 0:
                self.verdict = VERDICT_HOLD
                self.rail_mv = RAIL_MV_REST
                return self.verdict
            if len(eps_residue) != 3 or any(
                int(r) < -WORM_RESIDUE_MAX_5B or int(r) > WORM_RESIDUE_MAX_5B
                for r in eps_residue
            ):
                self.monotone_or_fuse = 1
                self.verdict = VERDICT_KILL
                self.rail_mv = RAIL_MV_REST
                return self.verdict

            frame_bytes, next_tag = pack_worm_frame256(
                eps_residue,
                VERDICT_OPEN,
                0,
                epoch_low,
                cycle_n,
                tau_return,
                l01_seal,
                self.chain_tag64,
            )
            self.slots[self.wr_ptr] = frame_bytes
            self.wr_ptr = (self.wr_ptr + 1) & (BOUNDARY_RING_SLOTS - 1)
            self.used_slots += 1
            self.bits_used = self.used_slots * BOUNDARY_FRAME_BITS
            self.total_committed_ever += 1
            self.chain_tag64 = next_tag
            self.verdict = VERDICT_OPEN
            self.rail_mv = RAIL_MV_OPEN
            return self.verdict

        self.verdict = VERDICT_TRAP if anomaly_trap_req != 0 else VERDICT_HOLD
        self.rail_mv = RAIL_MV_REST
        return self.verdict


# 5. Division-Free WHT8 & NTT8 over Fermat Prime p = 65537
def wht8_forward(in_vec: Sequence[int]) -> Tuple[int, ...]:
    s1 = [0] * 8
    s2 = [0] * 8
    out = [0] * 8
    for i in range(0, 8, 2):
        s1[i] = int(in_vec[i]) + int(in_vec[i + 1])
        s1[i + 1] = int(in_vec[i]) - int(in_vec[i + 1])
    for i in range(0, 8, 4):
        s2[i] = s1[i] + s1[i + 2]
        s2[i + 1] = s1[i + 1] + s1[i + 3]
        s2[i + 2] = s1[i] - s1[i + 2]
        s2[i + 3] = s1[i + 1] - s1[i + 3]
    for i in range(4):
        out[i] = s2[i] + s2[i + 4]
        out[i + 4] = s2[i] - s2[i + 4]
    return tuple(out)


def wht8_roundtrip_and_parseval(in_vec: Sequence[int], rx_freq_vec: Sequence[int]) -> bool:
    if any(abs(int(in_vec[i])) > WHT8_MAX_TIME_MAG for i in range(8)):
        return False
    if any(abs(int(rx_freq_vec[i])) > WHT8_MAX_FREQ_MAG for i in range(8)):
        return False
    back = wht8_forward(rx_freq_vec)
    if any(back[i] != int(in_vec[i]) * 8 for i in range(8)):
        return False
    e_time = sum(int(in_vec[i]) * int(in_vec[i]) for i in range(8))
    e_freq = sum(int(rx_freq_vec[i]) * int(rx_freq_vec[i]) for i in range(8))
    return e_freq == 8 * e_time


def mod65537_reduce(x: int) -> int:
    x &= 0xFFFFFFFF
    lo = x & 0xFFFF
    hi = x >> 16
    diff = lo - hi
    if diff < 0:
        diff += NTT65537_MOD
    return diff


def mod65537_mul(a: int, b: int) -> int:
    a = mod65537_reduce(a)
    b = mod65537_reduce(b)
    if a == 65536 and b == 65536:
        return 1
    if a == 65536:
        return 0 if b == 0 else (NTT65537_MOD - b)
    if b == 65536:
        return 0 if a == 0 else (NTT65537_MOD - a)
    prod = a * b
    lo = prod & 0xFFFF
    hi = prod >> 16
    diff = lo - hi
    if diff < 0:
        diff += NTT65537_MOD
    return diff


def _ntt65537_core(in_vec: Sequence[int], roots: Sequence[int]) -> List[int]:
    a = [mod65537_reduce(int(in_vec[BITREV8_LUT[i]])) for i in range(8)]
    for i in range(0, 8, 2):
        t = mod65537_mul(a[i + 1], roots[0])
        u = a[i]
        s = u + t - (NTT65537_MOD if (u + t) >= NTT65537_MOD else 0)
        d = (u - t) if u >= t else (u + NTT65537_MOD - t)
        a[i], a[i + 1] = s, d
    for i in range(0, 8, 4):
        for off, r_idx in ((0, 0), (1, 2)):
            u = a[i + off]
            t = mod65537_mul(a[i + off + 2], roots[r_idx])
            s = u + t - (NTT65537_MOD if (u + t) >= NTT65537_MOD else 0)
            d = (u - t) if u >= t else (u + NTT65537_MOD - t)
            a[i + off], a[i + off + 2] = s, d
    for j in range(4):
        u = a[j]
        t = mod65537_mul(a[j + 4], roots[j])
        s = u + t - (NTT65537_MOD if (u + t) >= NTT65537_MOD else 0)
        d = (u - t) if u >= t else (u + NTT65537_MOD - t)
        a[j], a[j + 4] = s, d
    return a


def ntt8_65537_forward(in_vec: Sequence[int]) -> Tuple[int, ...]:
    return tuple(_ntt65537_core(in_vec, NTT8_OMEGA_FWD))


def ntt8_65537_inverse(freq_vec: Sequence[int]) -> Tuple[int, ...]:
    raw = _ntt65537_core(freq_vec, NTT8_OMEGA_INV)
    return tuple(mod65537_mul(v, NTT65537_INV_N8) for v in raw)


def ntt8_65537_verify_parseval(in_vec: Sequence[int], freq_vec: Sequence[int]) -> bool:
    if any(int(v) < 0 or int(v) >= NTT65537_MOD for v in in_vec):
        return False
    if any(int(v) < 0 or int(v) >= NTT65537_MOD for v in freq_vec):
        return False
    e_time = 0
    e_freq = 0
    for i in range(8):
        dual_idx = (8 - i) & 7
        e_time += mod65537_mul(int(in_vec[i]), int(in_vec[i]))
        if e_time >= NTT65537_MOD:
            e_time -= NTT65537_MOD
        e_freq += mod65537_mul(int(freq_vec[i]), int(freq_vec[dual_idx]))
        if e_freq >= NTT65537_MOD:
            e_freq -= NTT65537_MOD
    return mod65537_mul(e_time, 8) == e_freq


# 6. Canonical 64-Byte BIG_ENDIAN Wire Codec & SHA-256 Five-Pillar Gate
@dataclass(frozen=True)
class WireRequest:
    cycle_n: int
    n_star_limit: int
    state_word: int
    rx_loopback_word: int
    feistel_key32: int
    integrity_num: int
    integrity_den: int
    requested_mv: int
    pillar_id: int
    is_pressure: int = 0
    ambiguity_flag: int = 0
    swarm_conflict: int = 0
    l01_warrant_ok: int = 0
    hw_readback_ok: int = 0
    l01_seal_tag: int = 0


def pack_canonical_wire64(req: WireRequest, prev_sha256: bytes, verdict: int) -> bytes:
    flags = (
        (0x01 if req.is_pressure != 0 else 0)
        | (0x02 if req.ambiguity_flag != 0 else 0)
        | (0x04 if req.swarm_conflict != 0 else 0)
        | (0x08 if req.l01_warrant_ok != 0 else 0)
        | (0x10 if req.hw_readback_ok != 0 else 0)
    )
    out = (
        prev_sha256[:7]
        + bytes([req.pillar_id & 0xFF])
        + (req.cycle_n & UINT64_MAX).to_bytes(8, "big")
        + (req.n_star_limit & UINT64_MAX).to_bytes(8, "big")
        + (req.state_word & UINT64_MAX).to_bytes(8, "big")
        + (req.rx_loopback_word & UINT64_MAX).to_bytes(8, "big")
        + (req.integrity_num & 0xFFFFFFFF).to_bytes(4, "big")
        + (req.integrity_den & 0xFFFFFFFF).to_bytes(4, "big")
        + (req.feistel_key32 & 0xFFFFFFFF).to_bytes(4, "big")
        + (req.requested_mv & 0xFFFF).to_bytes(2, "big")
        + bytes([verdict & 0xFF, flags])
        + (req.l01_seal_tag & UINT64_MAX).to_bytes(8, "big")
    )
    assert len(out) == 64
    return out


@dataclass
class CanonicalWireGate:
    verdict: int = VERDICT_HOLD
    monotone_kill_fuse: int = 0
    trap_latch: int = 0
    output_mv: int = RAIL_MV_REST
    expected_n: int = 1
    chain_sha256: bytes = field(
        default_factory=lambda: hashlib.sha256(b"ROSETTA_OMNI_WIRE64_V1_1").digest()
    )

    def _append_wire(self, req: WireRequest, verdict: int) -> None:
        wire64 = pack_canonical_wire64(req, self.chain_sha256, verdict)
        self.chain_sha256 = hashlib.sha256(self.chain_sha256 + wire64).digest()

    def dispatch(self, req: WireRequest) -> int:
        if self.monotone_kill_fuse != 0:
            self.verdict = VERDICT_KILL
            self.output_mv = RAIL_MV_REST
            return self.verdict

        clock_ok = req.cycle_n == self.expected_n and self.expected_n != UINT64_MAX
        if clock_ok:
            self.expected_n += 1

        topo_ok = (
            feistel64_return_bus_xor(req.state_word, req.rx_loopback_word, req.feistel_key32) == 0
        )
        integ_ok = (
            req.integrity_den > 0
            and req.integrity_num <= req.integrity_den
            and (req.integrity_num * INTEGRITY_EXACT_DEN >= INTEGRITY_MIN_NUM * req.integrity_den)
        )

        if (
            not clock_ok
            or not topo_ok
            or not integ_ok
            or req.requested_mv <= 0
            or req.requested_mv > RAIL_MV_OPEN
            or req.is_pressure != 0
            or req.ambiguity_flag != 0
            or req.pillar_id < PILLAR_I_GATE_EVAL
            or req.pillar_id > PILLAR_V_SWARM_COORD
        ):
            self.monotone_kill_fuse = 1
            self.verdict = VERDICT_KILL
            self.output_mv = RAIL_MV_REST
            self._append_wire(req, VERDICT_KILL)
            return self.verdict

        if self.trap_latch != 0 or req.swarm_conflict != 0 or req.cycle_n >= req.n_star_limit:
            self.trap_latch = 1
            self.verdict = VERDICT_TRAP
            self.output_mv = RAIL_MV_REST
            self._append_wire(req, VERDICT_TRAP)
            return self.verdict

        if req.pillar_id == PILLAR_II_LEDGER_COMMIT:
            if req.l01_warrant_ok != 0 and req.hw_readback_ok != 0 and req.l01_seal_tag != 0:
                self.verdict = VERDICT_OPEN
                self.output_mv = req.requested_mv
                self._append_wire(req, VERDICT_OPEN)
                return self.verdict

        self.verdict = VERDICT_HOLD
        self.output_mv = RAIL_MV_REST
        return self.verdict

    def l01_recover(self, l01_token: int, clear_trap: int, reset_kill: int) -> bool:
        if l01_token != L01_CANONICAL_TOKEN:
            return False
        if clear_trap != 0 and self.monotone_kill_fuse == 0:
            self.trap_latch = 0
            self.verdict = VERDICT_HOLD
            self.output_mv = RAIL_MV_REST
        if reset_kill != 0:
            self.monotone_kill_fuse = 0
            self.trap_latch = 0
            self.verdict = VERDICT_HOLD
            self.output_mv = RAIL_MV_REST
        self.chain_sha256 = hashlib.sha256(
            self.chain_sha256 + b"L01_RECOVERY_WITNESS"
        ).digest()
        return True
