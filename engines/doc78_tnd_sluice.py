#!/usr/bin/env python3
"""
Rosetta-OMNI-Codex v1.2 — Document 78 Holistic 5-Tuple Cross-Involution
& Galvanic Deadtime Consequence Sluice (Python 3.10+ Exact-Integer Twin)
=======================================================================
Locked at XOR == 0 with src/doc78_tnd_sluice.c and rtl/doc78_tnd_sluice.sv.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Tuple

UINT64_MAX: int = (1 << 64) - 1

DOC78_DEFAULT_SALT: int = 0x243F6A8885A308D3
DOC78_VALID_WITNESS: int = 0xCAFEBABE1337D00D
DOC78_L01_RESET_TOKEN: int = 0x5249534F525F4C31

DOC78_GATE_KILL: int = 0x00
DOC78_GATE_SAFE_STOP: int = 0x3C
DOC78_GATE_HOLD: int = 0x5A
DOC78_GATE_OPEN: int = 0xA5

_SIGMA_TAG_NEG: int = 0xD1B54A32D192ED03
_SIGMA_TAG_ZERO: int = 0x5A5A5A5A5A5A5A5A
_SIGMA_TAG_POS: int = 0xBF58476D1CE4E5B9
_SIGMA_TAG_BAD: int = 0xDEAD0000DEAD0001


def _rotl64(v: int, s: int) -> int:
    v &= UINT64_MAX
    sh = s & 63
    if sh == 0:
        return v
    return ((v << sh) | (v >> (64 - sh))) & UINT64_MAX


def doc78_arx_mix(a: int, b: int) -> int:
    z = (a ^ b) & UINT64_MAX
    z = (z + _rotl64(z, 27)) & UINT64_MAX
    z = (z ^ _rotl64(z, 50)) & UINT64_MAX
    z = (z + 0x9E3779B97F4A7C15) & UINT64_MAX
    return (z ^ (z >> 31)) & UINT64_MAX


def _sigma_tag(sigma: int) -> int:
    if sigma == -1:
        return _SIGMA_TAG_NEG
    if sigma == 0:
        return _SIGMA_TAG_ZERO
    if sigma == 1:
        return _SIGMA_TAG_POS
    return (_SIGMA_TAG_BAD ^ (sigma & 0xFFFFFFFF)) & UINT64_MAX


@dataclass(frozen=True)
class Doc78Tuple5:
    x: int
    theta: int
    k_rule: int
    sigma: int
    m_mem: int


@dataclass(frozen=True)
class Doc78ProductState:
    plus: Doc78Tuple5
    minus: Doc78Tuple5


def doc78_hash_s_rev(s: Doc78Tuple5) -> Tuple[int, int, int, int]:
    w0 = (s.x & UINT64_MAX) ^ 0x243F6A8885A308D3
    w1 = (s.theta & UINT64_MAX) ^ 0x13198A2E03707344
    w2 = (s.k_rule & UINT64_MAX) ^ 0xA4093822299F31D0
    w3 = doc78_arx_mix(s.m_mem & UINT64_MAX, _sigma_tag(s.sigma))
    for _ in range(4):
        w0 = doc78_arx_mix(w0, w1)
        w1 = doc78_arx_mix(w1, w2)
        w2 = doc78_arx_mix(w2, w3)
        w3 = doc78_arx_mix(w3, w0)
    return (w0, w1, w2, w3)


def doc78_hash_xor_diff(a: Tuple[int, int, int, int], b: Tuple[int, int, int, int]) -> int:
    return (a[0] ^ b[0]) | (a[1] ^ b[1]) | (a[2] ^ b[2]) | (a[3] ^ b[3])


def doc78_op_f_plus(s: Doc78Tuple5, salt: int = DOC78_DEFAULT_SALT) -> Doc78Tuple5:
    k_bind = doc78_arx_mix(s.k_rule, salt)
    x1 = (s.x ^ doc78_arx_mix(s.m_mem, k_bind)) & UINT64_MAX
    th1 = (s.theta ^ doc78_arx_mix(x1, k_bind ^ 0x9E3779B97F4A7C15)) & UINT64_MAX
    m1 = (s.m_mem ^ doc78_arx_mix(th1, k_bind ^ 0xBF58476D1CE4E5B9)) & UINT64_MAX
    return Doc78Tuple5(x=x1, theta=th1, k_rule=s.k_rule & UINT64_MAX, sigma=s.sigma, m_mem=m1)


def doc78_op_f_minus(s: Doc78Tuple5, salt: int = DOC78_DEFAULT_SALT) -> Doc78Tuple5:
    k_bind = doc78_arx_mix(s.k_rule, salt)
    m0 = (s.m_mem ^ doc78_arx_mix(s.theta, k_bind ^ 0xBF58476D1CE4E5B9)) & UINT64_MAX
    th0 = (s.theta ^ doc78_arx_mix(s.x, k_bind ^ 0x9E3779B97F4A7C15)) & UINT64_MAX
    x0 = (s.x ^ doc78_arx_mix(m0, k_bind)) & UINT64_MAX
    return Doc78Tuple5(x=x0, theta=th0, k_rule=s.k_rule & UINT64_MAX, sigma=s.sigma, m_mem=m0)


def doc78_cross_involution(s: Doc78ProductState, salt: int = DOC78_DEFAULT_SALT) -> Doc78ProductState:
    return Doc78ProductState(
        plus=doc78_op_f_minus(s.minus, salt),
        minus=doc78_op_f_plus(s.plus, salt),
    )


@dataclass
class Doc78TndSluice:
    protocol_salt: int = DOC78_DEFAULT_SALT
    valid_witness: int = DOC78_VALID_WITNESS
    max_cycle_budget: int = 8
    deadtime_cycles: int = 4

    cycle_coord: int = 0
    kill_latched: int = 0
    gate_state: int = DOC78_GATE_HOLD
    actuate_enable: int = 0
    active_polarity: int = 0
    last_nonzero_polarity: int = 0
    deadtime_rem: int = 0
    kill_event_count: int = 0

    def step(
        self,
        s0: Doc78ProductState,
        w_ext_token: int,
        *,
        bus_fault_plus_m: int = 0,
        bus_fault_k: int = 0,
        l01_reset_stb: int = 0,
        l01_reset_token: int = 0,
    ) -> Tuple[int, int, int, int, int, int, int, int, int]:
        """Returns (cycle_coord, gate_state, actuate_enable, active_polarity, deadtime_rem, kill_latched, kill_event_count, s1_plus_x, s1_minus_x)."""
        s1 = doc78_cross_involution(s0, self.protocol_salt)
        s1_rx = Doc78ProductState(
            plus=Doc78Tuple5(
                x=s1.plus.x,
                theta=s1.plus.theta,
                k_rule=(s1.plus.k_rule ^ bus_fault_k) & UINT64_MAX,
                sigma=s1.plus.sigma,
                m_mem=(s1.plus.m_mem ^ bus_fault_plus_m) & UINT64_MAX,
            ),
            minus=s1.minus,
        )
        s2 = doc78_cross_involution(s1_rx, self.protocol_salt)

        cyc_pre = self.cycle_coord
        if self.cycle_coord != UINT64_MAX:
            self.cycle_coord += 1

        sigma_valid = (s0.plus.sigma in (-1, 0, 1)) and (s0.minus.sigma in (-1, 0, 1))
        sigma_antiparallel = (s0.plus.sigma + s0.minus.sigma) == 0

        if l01_reset_stb != 0:
            if (
                l01_reset_token == DOC78_L01_RESET_TOKEN
                and sigma_valid
                and sigma_antiparallel
                and s0.plus.sigma == 0
                and bus_fault_plus_m == 0
                and bus_fault_k == 0
                and s0.plus.k_rule == s0.minus.k_rule
            ):
                self.kill_latched = 0
                self.gate_state = DOC78_GATE_HOLD
                self.actuate_enable = 0
                self.active_polarity = 0
                self.last_nonzero_polarity = 0
                self.deadtime_rem = self.deadtime_cycles
                self.cycle_coord = 0
            else:
                self.kill_latched = 1
                self.gate_state = DOC78_GATE_KILL
                self.actuate_enable = 0
                self.active_polarity = 0
                self.deadtime_rem = self.deadtime_cycles
                if self.kill_event_count != UINT64_MAX:
                    self.kill_event_count += 1
            return (
                self.cycle_coord,
                self.gate_state,
                self.actuate_enable,
                self.active_polarity,
                self.deadtime_rem,
                self.kill_latched,
                self.kill_event_count,
                s1.plus.x,
                s1.minus.x,
            )

        k_invariant_ok = (
            s0.plus.k_rule == s0.minus.k_rule
            and s2.plus.k_rule == s0.plus.k_rule
            and s2.minus.k_rule == s0.minus.k_rule
        )
        res_p = (s0.plus.x ^ s2.plus.x) | (s0.plus.theta ^ s2.plus.theta) | (s0.plus.m_mem ^ s2.plus.m_mem)
        res_m = (s0.minus.x ^ s2.minus.x) | (s0.minus.theta ^ s2.minus.theta) | (s0.minus.m_mem ^ s2.minus.m_mem)
        h_diff = doc78_hash_xor_diff(doc78_hash_s_rev(s0.plus), doc78_hash_s_rev(s2.plus)) | doc78_hash_xor_diff(
            doc78_hash_s_rev(s0.minus), doc78_hash_s_rev(s2.minus)
        )

        req_sigma = s0.plus.sigma if sigma_valid else 0
        shoot_through = (self.active_polarity == 1 and req_sigma == -1) or (
            self.active_polarity == -1 and req_sigma == 1
        )
        hard_fault = (
            self.kill_latched != 0
            or not sigma_valid
            or not sigma_antiparallel
            or not k_invariant_ok
            or (res_p | res_m | h_diff) != 0
            or shoot_through
        )

        if hard_fault:
            if self.kill_latched == 0 and self.kill_event_count != UINT64_MAX:
                self.kill_event_count += 1
            self.kill_latched = 1
            self.gate_state = DOC78_GATE_KILL
            self.actuate_enable = 0
            self.active_polarity = 0
            self.deadtime_rem = self.deadtime_cycles
        elif cyc_pre > self.max_cycle_budget:
            self.gate_state = DOC78_GATE_SAFE_STOP
            self.actuate_enable = 0
            self.active_polarity = 0
        elif req_sigma == 0:
            self.gate_state = DOC78_GATE_HOLD
            self.actuate_enable = 0
            self.active_polarity = 0
            if self.deadtime_rem > 0:
                self.deadtime_rem -= 1
        elif (
            self.last_nonzero_polarity != 0
            and req_sigma != self.last_nonzero_polarity
            and self.deadtime_rem > 0
        ) or (w_ext_token != self.valid_witness):
            self.gate_state = DOC78_GATE_HOLD
            self.actuate_enable = 0
            self.active_polarity = 0
            if self.deadtime_rem > 0:
                self.deadtime_rem -= 1
        else:
            self.gate_state = DOC78_GATE_OPEN
            self.actuate_enable = 1
            self.active_polarity = req_sigma
            self.last_nonzero_polarity = req_sigma
            self.deadtime_rem = self.deadtime_cycles

        return (
            self.cycle_coord,
            self.gate_state,
            self.actuate_enable,
            self.active_polarity,
            self.deadtime_rem,
            self.kill_latched,
            self.kill_event_count,
            s1.plus.x,
            s1.minus.x,
        )
