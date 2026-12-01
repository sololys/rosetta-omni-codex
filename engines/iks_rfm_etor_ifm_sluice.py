#!/usr/bin/env python3
"""
Rosetta-OMNI-Codex v1.3 — Elementary Consequence Sluice Chain (Python Kernel)
=============================================================================
Exact-integer reference twin of include/iks_rfm_etor_ifm_sluice.h and
rtl/iks_rfm_etor_ifm_sluice.sv (IKS -> RFM -> Rosetta -> E-TOR/DST -> IFM).
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Tuple

IREI_GATE_KILL = 0x00
IREI_GATE_HOLD = 0x3C
IREI_GATE_TRAP = 0x5A
IREI_GATE_OPEN = 0xA5

IREI_LAT_ACTIVE_MAX = 25000
IREI_LAT_LOCKED_MAX = 30000
IREI_HEAT_KRJ_PER_BIT = 2854
IREI_L01_TOKEN_MAGIC = 0x5249534F
IREI_WAL_GENESIS_TAG = 0x811C9DC5


def rotl16_5(v: int) -> int:
    x = v & 0xFFFF
    return ((x << 5) | (x >> 11)) & 0xFFFF


def rotl16_11(v: int) -> int:
    x = v & 0xFFFF
    return ((x << 11) | (x >> 5)) & 0xFFFF


def rotl32_7(v: int) -> int:
    x = v & 0xFFFFFFFF
    return ((x << 7) | (x >> 25)) & 0xFFFFFFFF


def irei_naive_simultaneous_step(
    s_a: int, s_b: int, m_ab: int, m_ba: int
) -> Tuple[int, int]:
    out_a = (s_a ^ (s_b & m_ba)) & 0xFFFF
    out_b = (s_b ^ (s_a & m_ab)) & 0xFFFF
    return out_a, out_b


def irei_iks_feistel_fwd(s_a: int, s_b: int, m_ab: int, m_ba: int) -> int:
    t_a = (s_a ^ rotl16_5((s_b & m_ba) & 0xFFFF)) & 0xFFFF
    t_b = (s_b ^ rotl16_11((t_a & m_ab) & 0xFFFF)) & 0xFFFF
    return ((t_a << 16) | t_b) & 0xFFFFFFFF


def irei_iks_feistel_inv(packed_t: int, m_ab: int, m_ba: int) -> int:
    r_a = (packed_t >> 16) & 0xFFFF
    r_b = packed_t & 0xFFFF
    u_b = (r_b ^ rotl16_11((r_a & m_ab) & 0xFFFF)) & 0xFFFF
    u_a = (r_a ^ rotl16_5((u_b & m_ba) & 0xFFFF)) & 0xFFFF
    return ((u_a << 16) | u_b) & 0xFFFFFFFF


def irei_landauer_krj(n_bits: int) -> int:
    b = n_bits & 0xFFFF
    return (
        (b << 11) + (b << 9) + (b << 8) + (b << 5) + (b << 2) + (b << 1)
    ) & 0xFFFFFFFF


@dataclass(frozen=True)
class IreiStepIn:
    tick_in: int
    s_a: int = 0xCAFE
    s_b: int = 0xBABE
    m_ab: int = 0xFFFF
    m_ba: int = 0xFFFF
    rfm_fault_xor: int = 0
    tag_sym: int = 0xA55A
    tag_ctl: int = 0xA55A
    tag_hw: int = 0xA55A
    cand_ifm_mask: int = 0x0005
    ifm_clear_mask: int = 0x0000
    g_barrier: int = -50
    pi_risk: int = 120
    tau_limit: int = 500
    latency_ticks: int = 12000
    paid_heat_krj: int = 6000
    w_ext_id: int = 0x1001
    claim_d2_reversible: int = 0
    req_raw_export: int = 0
    l01_reset_stb: int = 0
    l01_token: int = 0


@dataclass(frozen=True)
class IreiStepOut:
    gate_state: int
    rail_mv: int
    rfm_p: int
    ifm_fuse: int
    kill_latched: int
    trap_latched: int
    commit_count: int
    wal_tag: int


class IreiSluice:
    def __init__(self) -> None:
        self.last_tick = 0
        self.rfm_a = 0
        self.rfm_b = 0
        self.m_ab_q = 0
        self.m_ba_q = 0
        self.rfm_p = 0
        self.rosetta_tag_q = 0
        self.cand_ifm_q = 0
        self.ifm_fuse_q = 0
        self.kill_latched = 0
        self.trap_latched = 0
        self.commit_count = 0
        self.wal_tag = IREI_WAL_GENESIS_TAG

    def logic_reset(self) -> None:
        self.rfm_a = 0
        self.rfm_b = 0
        self.m_ab_q = 0
        self.m_ba_q = 0
        self.rfm_p = 0
        self.rosetta_tag_q = 0
        self.cand_ifm_q = 0

    def step(self, inp: IreiStepIn) -> IreiStepOut:
        l01_ok = 1 if (inp.l01_reset_stb != 0 and inp.l01_token == IREI_L01_TOKEN_MAGIC) else 0
        bad_rc102 = 1 if inp.claim_d2_reversible != 0 else 0
        bad_raw = 1 if inp.req_raw_export != 0 else 0
        bad_ros = (
            1
            if (
                inp.tag_sym != inp.tag_ctl
                or inp.tag_ctl != inp.tag_hw
                or (self.rfm_p == 1 and inp.tag_sym != self.rosetta_tag_q)
            )
            else 0
        )
        bad_ifm = 1 if (inp.ifm_clear_mask & self.ifm_fuse_q) != 0 else 0
        bad_p1_k = (
            1
            if (
                self.rfm_p == 1
                and (inp.g_barrier >= 0 or inp.latency_ticks > IREI_LAT_LOCKED_MAX)
            )
            else 0
        )
        non_tick_kill = bad_rc102 | bad_raw | bad_ros | bad_ifm | bad_p1_k
        tick_u16 = inp.tick_in & 0xFFFF
        l01_tick_ok = (
            1 if (tick_u16 > self.last_tick or (self.last_tick == 0xFFFF and tick_u16 == 1)) else 0
        )
        l01_reepoch = (
            1
            if (
                l01_ok == 1
                and non_tick_kill == 0
                and l01_tick_ok == 1
                and (
                    self.kill_latched != 0
                    or self.trap_latched != 0
                    or self.last_tick == 0xFFFF
                )
            )
            else 0
        )

        bad_tick = 1 if (l01_reepoch == 0 and (inp.tick_in & 0xFFFF) <= self.last_tick) else 0
        hard_kill = non_tick_kill | bad_tick

        out_state = IREI_GATE_HOLD
        actuate = 0

        if l01_reepoch == 1:
            t16 = inp.tick_in & 0xFFFF
            l01_mix = (
                self.wal_tag ^ IREI_L01_TOKEN_MAGIC ^ (((self.commit_count & 0xFFFF) << 16) | t16)
            ) & 0xFFFFFFFF
            self.wal_tag = (rotl32_7(l01_mix) + (self.ifm_fuse_q & 0xFFFF)) & 0xFFFFFFFF
            self.last_tick = t16
            self.kill_latched = 0
            self.trap_latched = 0
            self.rfm_p = 0
            out_state = IREI_GATE_HOLD
        else:
            if bad_tick == 0:
                self.last_tick = inp.tick_in & 0xFFFF

            if hard_kill != 0:
                self.kill_latched = 1
                self.rfm_p = 0
                out_state = IREI_GATE_KILL
            elif self.kill_latched != 0:
                out_state = IREI_GATE_KILL
            elif self.trap_latched != 0:
                out_state = IREI_GATE_TRAP
            elif self.rfm_p == 0:
                self.rfm_a = (((inp.s_a & 0xFFFF) << 16) | (inp.s_b & 0xFFFF)) & 0xFFFFFFFF
                self.rfm_b = irei_iks_feistel_fwd(inp.s_a, inp.s_b, inp.m_ab, inp.m_ba)
                self.m_ab_q = inp.m_ab & 0xFFFF
                self.m_ba_q = inp.m_ba & 0xFFFF
                self.rosetta_tag_q = inp.tag_sym & 0xFFFF
                self.cand_ifm_q = inp.cand_ifm_mask & 0xFFFF
                self.rfm_p = 1
                out_state = IREI_GATE_HOLD
            else:
                mask_tamper = (
                    1
                    if ((inp.m_ab & 0xFFFF) != self.m_ab_q or (inp.m_ba & 0xFFFF) != self.m_ba_q)
                    else 0
                )
                rx_b = (self.rfm_b ^ inp.rfm_fault_xor) & 0xFFFFFFFF
                rec = irei_iks_feistel_inv(rx_b, self.m_ab_q, self.m_ba_q)
                self.rfm_p = 0

                if mask_tamper != 0 or rec != self.rfm_a:
                    self.trap_latched = 1
                    out_state = IREI_GATE_TRAP
                elif inp.latency_ticks > IREI_LAT_ACTIVE_MAX or inp.pi_risk >= inp.tau_limit:
                    self.trap_latched = 1
                    out_state = IREI_GATE_TRAP
                else:
                    delta_ifm = (self.cand_ifm_q & (~self.ifm_fuse_q & 0xFFFF)) & 0xFFFF
                    delta_pop = delta_ifm.bit_count()
                    req_heat = irei_landauer_krj(delta_pop)

                    if (
                        inp.w_ext_id == 0
                        or (inp.paid_heat_krj & 0xFFFF) < req_heat
                        or self.commit_count == 0xFFFF
                    ):
                        out_state = IREI_GATE_HOLD
                    else:
                        fuse_next = (self.ifm_fuse_q | delta_ifm) & 0xFFFF
                        tag_pack = ((self.rosetta_tag_q << 16) | fuse_next) & 0xFFFFFFFF
                        mix_in = (self.wal_tag ^ self.rfm_a ^ tag_pack) & 0xFFFFFFFF
                        self.ifm_fuse_q = fuse_next
                        self.commit_count = self.commit_count + 1
                        self.wal_tag = (rotl32_7(mix_in) + (inp.w_ext_id & 0xFFFF)) & 0xFFFFFFFF
                        out_state = IREI_GATE_OPEN
                        actuate = 1

        return IreiStepOut(
            gate_state=out_state,
            rail_mv=5000 if actuate else 0,
            rfm_p=self.rfm_p,
            ifm_fuse=self.ifm_fuse_q,
            kill_latched=self.kill_latched,
            trap_latched=self.trap_latched,
            commit_count=self.commit_count,
            wal_tag=self.wal_tag,
        )
