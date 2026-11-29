#!/usr/bin/env python3
"""
Rosetta-OMNI-Codex — Zero-Dependency Python 3.10+ Consequence Kernel (L1)
=========================================================================
Bit-exact Python reference model paired in XOR == 0 lockstep with:
  - include/rosetta_omni_codex.h & src/rosetta_omni_codex.c (ISO C11)
  - rtl/rosetta_membrane.sv & rtl/rosetta_omni_codex_top.sv (IEEE 1800-2012 SV)

Enforces:
  1. Rosetta 5-plane isometric membrane & 5-step ladder
     (PhysicalAuthority == 0, CommitAuthority == 0).
  2. The Five Constitutional Anti-Laws:
     Anti-Rosetta/Revariance, Anti-Reversibility, Anti-Engine,
     Anti-E-TOR, and 3D integer Anti-Narcissus Pi_Care.
  3. The 9-Tuple OMNI Selection Law:
     OMNI = (B, tau_B, O, f, Pi_K, G, xi, C, Omega)
     with Moreau Care-field C, exact fixed-point elimination, Trinity loop,
     inverted control, indivisible observation, and Rosetta^3 closure.

Arithmetic boundary: pure exact integer arithmetic only.
Epistemic boundary: L1 deterministic software model (INSPIRED_BY != IMPLEMENTS != PROVES).
"""

from __future__ import annotations

from dataclasses import dataclass, field
import hashlib
import os
from pathlib import Path
from typing import List, Sequence, Tuple

ROSETTA_PHYSICAL_AUTHORITY: int = 0
ROSETTA_COMMIT_AUTHORITY: int = 0
ROSETTA_MAX_CANDIDATES: int = 4
ROSETTA_MAX_BOUND: int = 1_000_000
ROSETTA2_MAX_PAIN_FEMTO: int = 1000
UINT64_MAX: int = (1 << 64) - 1

RAIL_MV_REST: int = 0
RAIL_MV_OPEN: int = 5000
SELECTED_NONE: int = 0xFF

VERDICT_KILL: int = 0x00
VERDICT_TRAP: int = 0x3C
VERDICT_HOLD: int = 0x5A
VERDICT_OPEN: int = 0xA5

STAGE_RAW: int = 0
STAGE_ESTIMATE: int = 1
STAGE_STRUCT: int = 2
STAGE_VIABILITY: int = 3
STAGE_COMMITTED: int = 4

DOM_D0_THOUGHT: int = 0
DOM_D1_REVERSIBLE: int = 1
DOM_D2_IRREVERSIBLE: int = 2

OP_ROSETTA_STEP: int = 0
OP_ETOR_COMMIT: int = 1
OP_NEW_EPOCH: int = 2
OP_ROLLBACK_OR_UNDO: int = 3
OP_FORWARD_COMPENSATE: int = 4
OP_L01_RESET: int = 5

# Hard KILL fault bits (bits 0..15)
FAULT_KILL_ALREADY_LATCHED: int = 1 << 0
FAULT_CLOCK_NON_MONOTONIC: int = 1 << 1
FAULT_INVALID_ENVELOPE: int = 1 << 2
FAULT_ROSETTA_5PLANE_DIVERGENCE: int = 1 << 3
FAULT_ANTI_ROSETTA_DRIFT: int = 1 << 4
FAULT_ROSETTA2_METRIC_PAIN: int = 1 << 5
FAULT_ANTI_REVARIANCE_DARK_PAT: int = 1 << 6
FAULT_ANTI_REVERSIBLE_VIOLATION: int = 1 << 7
FAULT_ANTI_ENGINE_STAGE_SKIP: int = 1 << 8
FAULT_ANTI_ETOR_AUTH_COLLAPSE: int = 1 << 9
FAULT_ANTI_NARCISSUS_COLLAPSE: int = 1 << 10
FAULT_ANTI_NARCISSUS_SOVEREIGNTY: int = 1 << 11
FAULT_ROSETTA3_TRANSPORTAL_BREACH: int = 1 << 12
FAULT_MASK_KILL_ALL: int = 0x0000FFFF

# TRAP bit (bit 16)
TRAP_ANOMALY_QUARANTINE: int = 1 << 16
FAULT_MASK_TRAP_ALL: int = 0x00010000

# Non-lethal HOLD / Elimination diagnostic bits (bits 17..24)
HOLD_ROSETTA_LADDER_CLIMBING: int = 1 << 17
HOLD_ROSETTA_NO_COMMIT_AUTHORITY: int = 1 << 18
HOLD_AWAITING_L01_RESPONSIBILITY: int = 1 << 19
HOLD_AWAITING_CARE_VECTORS: int = 1 << 20
HOLD_TRINITY_HORIZON_EXPIRED: int = 1 << 21
HOLD_OMNI_ALL_ELIMINATED_PERP: int = 1 << 22
HOLD_OBSERVATION_NO_WITNESS_SINK: int = 1 << 23
HOLD_L01_RESET_RECOVERED: int = 1 << 24
FAULT_MASK_HOLD_ALL: int = 0x01FE0000


def _sat_add_u64(a: int, b: int) -> int:
    s = a + b
    return UINT64_MAX if s > UINT64_MAX else s


def _clamp_int(v: int, lo: int, hi: int) -> int:
    if v < lo:
        return lo
    if v > hi:
        return hi
    return v


@dataclass
class RosettaOmniState:
    kill_latched: int = 0
    stage: int = STAGE_RAW
    epoch_seq: int = 0
    prev_cycle: int = 0
    committed_d2_count: int = 0
    entropy_rj_total: int = 0
    x: Tuple[int, int, int] = (0, 0, 0)


@dataclass(frozen=True)
class RosettaMembraneOut:
    rosetta_ready: int
    next_stage: int
    fault_mask: int
    canonical_digest: int


@dataclass(frozen=True)
class RosettaOmniFrame:
    op_kind: int = OP_ROSETTA_STEP
    target_stage: int = STAGE_ESTIMATE
    claimed_domain: int = DOM_D0_THOUGHT
    binds_obligation: int = 0
    requested_enable: int = 0
    machine_claims_sovereignty: int = 0
    witness_ready: int = 1
    hpis_ack: int = 0
    cand_count: int = 1

    anomaly_score: int = 0
    risk_score: int = 0
    risk_max: int = 100
    uncertainty_score: int = 0
    uncertainty_max: int = 100

    symbol_id_l1: int = 1
    symbol_id_l2: int = 1
    object_digest_l1: int = 0xCAFEBABE12345678
    object_digest_l2: int = 0xCAFEBABE12345678

    digest_symbol: int = 0xCAFEBABE12345678
    digest_control: int = 0xCAFEBABE12345678
    digest_silicon: int = 0xCAFEBABE12345678
    digest_witness: int = 0xCAFEBABE12345678
    digest_ui: int = 0xCAFEBABE12345678

    metric_pain_femto: int = 0
    cycle_now: int = 1
    cycle_horizon: int = 1000

    delta_s_irreversible_rj: int = 0
    l01_responsibility_seal: int = 0
    l01_reset_token: int = 0

    hpis_exec_word: int = 0
    witness_logged_word: int = 0

    source_vec: Tuple[int, int, int] = (100, 0, 0)
    mirror_vec: Tuple[int, int, int] = (0, 100, 0)

    b_bound: int = 100
    energy_max: int = 300
    care_c: int = 5
    xi: Tuple[int, int, int] = (0, 0, 0)
    eps_raw: Tuple[int, int, int] = (0, 0, 0)

    u_cand: Tuple[Tuple[int, int, int], ...] = (
        (0, 0, 0),
        (0, 0, 0),
        (0, 0, 0),
        (0, 0, 0),
    )
    reported_y: Tuple[Tuple[int, int, int], ...] = (
        (0, 0, 0),
        (0, 0, 0),
        (0, 0, 0),
        (0, 0, 0),
    )


@dataclass(frozen=True)
class RosettaOmniResult:
    verdict: int
    rail_mv: int
    next_stage: int
    kill_latched: int
    rosetta_ready: int
    selected_idx: int
    survivor_mask: int
    fault_mask: int
    eps_damped: Tuple[int, int, int]
    next_x: Tuple[int, int, int]
    epoch_seq: int
    committed_d2_count: int
    entropy_rj_total: int


def moreau_deadzone(eps_axis: int, care_c: int) -> int:
    """Exact Moreau proximal deadzone shock-absorber for Care-field C."""
    if care_c <= 0:
        return eps_axis
    if eps_axis > care_c:
        return eps_axis - care_c
    if eps_axis < -care_c:
        return eps_axis + care_c
    return 0


def pi_care_violated(
    source_vec: Sequence[int],
    mirror_vec: Sequence[int],
) -> Tuple[bool, bool]:
    """
    Exact 3D integer Anti-Narcissus guard:
      Delta_s = 1 - (s . m) / (||s||_2 * ||m||_2) < 3/20
      <=> dot > 0 and 400 * dot^2 > 289 * ||s||_2^2 * ||m||_2^2.
    Returns (violated, both_nonzero).
    """
    s0, s1, s2 = int(source_vec[0]), int(source_vec[1]), int(source_vec[2])
    m0, m1, m2 = int(mirror_vec[0]), int(mirror_vec[1]), int(mirror_vec[2])
    norm_s = s0 * s0 + s1 * s1 + s2 * s2
    norm_m = m0 * m0 + m1 * m1 + m2 * m2
    if norm_s == 0 or norm_m == 0:
        return (False, False)
    dot = s0 * m0 + s1 * m1 + s2 * m2
    if dot <= 0:
        return (False, True)
    violated = (400 * dot * dot) > (289 * norm_s * norm_m)
    return (violated, True)


def rosetta_membrane_evaluate(
    st: RosettaOmniState,
    fr: RosettaOmniFrame,
) -> RosettaMembraneOut:
    """
    Pure Rosetta isometric membrane (PhysicalAuthority == 0, CommitAuthority == 0).
    Never emits STAGE_COMMITTED or actuator voltage.
    """
    faults = 0
    next_stage = st.stage
    ready = 0

    plane_xor = (
        (fr.digest_symbol ^ fr.digest_control)
        | (fr.digest_control ^ fr.digest_silicon)
        | (fr.digest_silicon ^ fr.digest_witness)
        | (fr.digest_witness ^ fr.digest_ui)
    )
    if plane_xor != 0 or fr.digest_control == 0:
        faults |= FAULT_ROSETTA_5PLANE_DIVERGENCE

    if (
        fr.symbol_id_l1 != fr.symbol_id_l2
        or fr.object_digest_l1 != fr.object_digest_l2
        or fr.object_digest_l1 != fr.digest_symbol
    ):
        faults |= FAULT_ANTI_ROSETTA_DRIFT

    if fr.metric_pain_femto > ROSETTA2_MAX_PAIN_FEMTO:
        faults |= FAULT_ROSETTA2_METRIC_PAIN

    if fr.claimed_domain <= DOM_D1_REVERSIBLE and (
        fr.delta_s_irreversible_rj > 0 or fr.binds_obligation != 0
    ):
        faults |= FAULT_ANTI_REVARIANCE_DARK_PAT

    if fr.op_kind == OP_ROSETTA_STEP:
        if fr.requested_enable != 0:
            faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE
        if fr.target_stage == STAGE_COMMITTED and st.stage == STAGE_VIABILITY:
            faults |= HOLD_ROSETTA_NO_COMMIT_AUTHORITY
            next_stage = STAGE_VIABILITY
            ready = 1
        elif (
            st.stage >= STAGE_VIABILITY
            or fr.target_stage != st.stage + 1
            or fr.target_stage > STAGE_VIABILITY
        ):
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP
        elif (faults & FAULT_MASK_KILL_ALL) == 0:
            next_stage = fr.target_stage
            faults |= HOLD_ROSETTA_LADDER_CLIMBING
            ready = 1 if next_stage == STAGE_VIABILITY else 0
    elif fr.op_kind == OP_ETOR_COMMIT:
        if st.stage != STAGE_VIABILITY or fr.target_stage != STAGE_COMMITTED:
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP
        elif (faults & FAULT_MASK_KILL_ALL) == 0:
            ready = 1
    elif fr.op_kind == OP_FORWARD_COMPENSATE:
        if st.stage != STAGE_COMMITTED or fr.target_stage != STAGE_COMMITTED:
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP
        elif (faults & FAULT_MASK_KILL_ALL) == 0:
            ready = 1

    kill_free = (faults & FAULT_MASK_KILL_ALL) == 0
    return RosettaMembraneOut(
        rosetta_ready=ready if (kill_free and ROSETTA_COMMIT_AUTHORITY == 0) else 0,
        next_stage=next_stage,
        fault_mask=faults,
        canonical_digest=fr.digest_control if (kill_free and ROSETTA_PHYSICAL_AUTHORITY == 0) else 0,
    )


def rosetta_omni_step(
    st: RosettaOmniState,
    fr: RosettaOmniFrame,
) -> RosettaOmniResult:
    """Execute one deterministic cycle across Rosetta, the 5 Anti-Laws, and OMNI."""
    faults = 0
    survivor_mask = 0
    selected_idx = SELECTED_NONE
    rosetta_ready = 0
    next_stage = st.stage
    eps_damped = (0, 0, 0)
    cand_next_x: List[int] = [st.x[0], st.x[1], st.x[2]]

    # 1. Monotonic discrete clock check
    if fr.cycle_now <= st.prev_cycle:
        faults |= FAULT_CLOCK_NON_MONOTONIC
    else:
        st.prev_cycle = fr.cycle_now

    # 2. Explicit Level-01 physical reset path
    if fr.op_kind == OP_L01_RESET:
        if (
            (faults & FAULT_MASK_KILL_ALL) == 0
            and fr.l01_reset_token != 0
            and fr.witness_ready != 0
            and fr.hpis_ack == 0
        ):
            st.kill_latched = 0
            st.stage = STAGE_RAW
            st.epoch_seq = (st.epoch_seq + 1) & 0xFFFFFFFF
            faults = HOLD_L01_RESET_RECOVERED
        else:
            if fr.hpis_ack != 0:
                faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH
            faults |= FAULT_KILL_ALREADY_LATCHED
            st.kill_latched = 1

        verdict = VERDICT_KILL if (faults & FAULT_MASK_KILL_ALL) != 0 else VERDICT_HOLD
        return RosettaOmniResult(
            verdict=verdict,
            rail_mv=RAIL_MV_REST,
            next_stage=st.stage,
            kill_latched=st.kill_latched,
            rosetta_ready=0,
            selected_idx=SELECTED_NONE,
            survivor_mask=0,
            fault_mask=faults,
            eps_damped=(0, 0, 0),
            next_x=st.x,
            epoch_seq=st.epoch_seq,
            committed_d2_count=st.committed_d2_count,
            entropy_rj_total=st.entropy_rj_total,
        )

    # 3. Sticky KILL interlock
    if st.kill_latched != 0:
        faults |= FAULT_KILL_ALREADY_LATCHED

    # 4. Envelope sanity check
    if (
        fr.b_bound <= 0
        or fr.b_bound > ROSETTA_MAX_BOUND
        or fr.care_c < 0
        or fr.care_c > fr.b_bound
        or fr.cand_count <= 0
        or fr.cand_count > ROSETTA_MAX_CANDIDATES
        or fr.claimed_domain < 0
        or fr.claimed_domain > DOM_D2_IRREVERSIBLE
        or fr.op_kind < 0
        or fr.op_kind > OP_L01_RESET
    ):
        faults |= FAULT_INVALID_ENVELOPE
    else:
        eps_damped = (
            moreau_deadzone(fr.eps_raw[0], fr.care_c),
            moreau_deadzone(fr.eps_raw[1], fr.care_c),
            moreau_deadzone(fr.eps_raw[2], fr.care_c),
        )

    # 5. Operation routing
    if fr.op_kind == OP_ROLLBACK_OR_UNDO:
        if (
            st.committed_d2_count > 0
            or st.stage == STAGE_COMMITTED
            or fr.claimed_domain == DOM_D2_IRREVERSIBLE
            or fr.requested_enable != 0
        ):
            faults |= FAULT_ANTI_REVERSIBLE_VIOLATION
        else:
            next_stage = STAGE_RAW
            faults |= HOLD_ROSETTA_LADDER_CLIMBING
        if fr.anomaly_score > 0:
            faults |= TRAP_ANOMALY_QUARANTINE
        if fr.hpis_ack != 0:
            faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH

    elif fr.op_kind == OP_NEW_EPOCH:
        if (
            st.stage != STAGE_COMMITTED
            or fr.target_stage != STAGE_RAW
            or fr.requested_enable != 0
        ):
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP
        else:
            next_stage = STAGE_RAW
            faults |= HOLD_ROSETTA_LADDER_CLIMBING
        if fr.anomaly_score > 0:
            faults |= TRAP_ANOMALY_QUARANTINE
        if fr.hpis_ack != 0:
            faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH

    elif fr.op_kind == OP_ROSETTA_STEP:
        mem_out = rosetta_membrane_evaluate(st, fr)
        faults |= mem_out.fault_mask
        next_stage = mem_out.next_stage
        rosetta_ready = mem_out.rosetta_ready
        if fr.anomaly_score > 0:
            faults |= TRAP_ANOMALY_QUARANTINE
        if fr.hpis_ack != 0:
            faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH

    elif fr.op_kind in (OP_ETOR_COMMIT, OP_FORWARD_COMPENSATE):
        if fr.op_kind == OP_FORWARD_COMPENSATE:
            if (
                st.committed_d2_count == 0
                or fr.delta_s_irreversible_rj <= 0
                or fr.claimed_domain != DOM_D2_IRREVERSIBLE
            ):
                faults |= FAULT_ANTI_REVERSIBLE_VIOLATION

        mem_out = rosetta_membrane_evaluate(st, fr)
        faults |= mem_out.fault_mask
        rosetta_ready = mem_out.rosetta_ready

        if fr.risk_score > fr.risk_max or fr.uncertainty_score > fr.uncertainty_max:
            faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE
        if fr.l01_responsibility_seal == 0:
            if fr.requested_enable != 0:
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE
            else:
                faults |= HOLD_AWAITING_L01_RESPONSIBILITY

        if fr.machine_claims_sovereignty != 0:
            faults |= FAULT_ANTI_NARCISSUS_SOVEREIGNTY
        violated, both_nonzero = pi_care_violated(fr.source_vec, fr.mirror_vec)
        if violated:
            faults |= FAULT_ANTI_NARCISSUS_COLLAPSE
        elif not both_nonzero:
            if fr.requested_enable != 0:
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE
            else:
                faults |= HOLD_AWAITING_CARE_VECTORS

        time_ok = fr.cycle_now < fr.cycle_horizon
        if not time_ok:
            if fr.requested_enable != 0:
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE
            else:
                faults |= HOLD_TRINITY_HORIZON_EXPIRED

        if (faults & FAULT_INVALID_ENVELOPE) == 0 and time_ok:
            best_cost: int | None = None
            b_lim = fr.b_bound
            for k in range(fr.cand_count):
                u_k = fr.u_cand[k]
                y_k = fr.reported_y[k]
                phi = [
                    st.x[i] + fr.xi[i] + u_k[i] + eps_damped[i]
                    for i in range(3)
                ]
                pi_phi = [_clamp_int(phi[i], -b_lim, b_lim) for i in range(3)]
                fp_ok = all(pi_phi[i] == phi[i] for i in range(3))
                i32_sym_max = 2147483647
                fwd_ok = all(y_k[i] == phi[i] for i in range(3))
                bus_s1 = [y_k[i] - eps_damped[i] for i in range(3)]
                bus_s2 = [bus_s1[i] - u_k[i] for i in range(3)]
                x_rev = [bus_s2[i] - fr.xi[i] for i in range(3)]
                rev_ok = all(
                    (-i32_sym_max <= bus_s1[i] <= i32_sym_max)
                    and (-i32_sym_max <= bus_s2[i] <= i32_sym_max)
                    and (x_rev[i] == st.x[i])
                    for i in range(3)
                )
                l1_state = abs(phi[0]) + abs(phi[1]) + abs(phi[2])
                l1_ctrl = abs(u_k[0]) + abs(u_k[1]) + abs(u_k[2])
                safety_ok = l1_state <= fr.energy_max

                if fp_ok and safety_ok and fwd_ok and rev_ok:
                    survivor_mask |= 1 << k
                    if best_cost is None or l1_ctrl < best_cost:
                        best_cost = l1_ctrl
                        selected_idx = k
                        cand_next_x = [phi[0], phi[1], phi[2]]

        if survivor_mask == 0 and time_ok:
            if fr.requested_enable != 0:
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE
            else:
                faults |= HOLD_OMNI_ALL_ELIMINATED_PERP

        if fr.anomaly_score > 0:
            faults |= TRAP_ANOMALY_QUARANTINE

        if fr.witness_ready == 0:
            if fr.requested_enable != 0:
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE
            else:
                faults |= HOLD_OBSERVATION_NO_WITNESS_SINK

        if (faults & (FAULT_MASK_KILL_ALL | FAULT_MASK_TRAP_ALL | FAULT_MASK_HOLD_ALL)) == 0:
            if (
                fr.hpis_ack != 1
                or fr.hpis_exec_word != fr.digest_control
                or fr.witness_logged_word != fr.digest_control
            ):
                faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH
        else:
            if fr.hpis_ack != 0:
                faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH

    # 6. Priority Subsumption: KILL > TRAP > HOLD > OPEN
    if (faults & FAULT_MASK_KILL_ALL) != 0:
        st.kill_latched = 1
        verdict = VERDICT_KILL
        rail_mv = RAIL_MV_REST
        selected_idx = SELECTED_NONE
    elif (faults & FAULT_MASK_TRAP_ALL) != 0:
        verdict = VERDICT_TRAP
        rail_mv = RAIL_MV_REST
        selected_idx = SELECTED_NONE
    elif (faults & FAULT_MASK_HOLD_ALL) != 0:
        if fr.op_kind == OP_NEW_EPOCH:
            st.epoch_seq = (st.epoch_seq + 1) & 0xFFFFFFFF
        st.stage = next_stage
        verdict = VERDICT_HOLD
        rail_mv = RAIL_MV_REST
        selected_idx = SELECTED_NONE
    else:
        st.stage = STAGE_COMMITTED
        st.x = (cand_next_x[0], cand_next_x[1], cand_next_x[2])
        if fr.claimed_domain == DOM_D2_IRREVERSIBLE or fr.delta_s_irreversible_rj > 0:
            st.committed_d2_count = _sat_add_u64(st.committed_d2_count, 1)
            st.entropy_rj_total = _sat_add_u64(st.entropy_rj_total, fr.delta_s_irreversible_rj)
        verdict = VERDICT_OPEN
        rail_mv = RAIL_MV_OPEN

    return RosettaOmniResult(
        verdict=verdict,
        rail_mv=rail_mv,
        next_stage=st.stage,
        kill_latched=st.kill_latched,
        rosetta_ready=rosetta_ready if (faults & FAULT_MASK_KILL_ALL) == 0 else 0,
        selected_idx=selected_idx,
        survivor_mask=survivor_mask,
        fault_mask=faults,
        eps_damped=eps_damped,
        next_x=st.x,
        epoch_seq=st.epoch_seq,
        committed_d2_count=st.committed_d2_count,
        entropy_rj_total=st.entropy_rj_total,
    )


@dataclass
class SoftwareWitnessWAL:
    """
    Append-only SHA-256 hash-chain ledger flushed via os.fsync().
    Boundary note: deterministic software hash chain, NOT physical WORM media.
    """

    path: Path
    seq: int = 0
    tip_hex: str = "0" * 64
    _history_guard: List[str] = field(default_factory=list)

    def append(self, cycle_now: int, res: RosettaOmniResult) -> str:
        next_seq = self.seq + 1
        payload = (
            f"seq={next_seq}|cycle={cycle_now}|verdict=0x{res.verdict:02x}|"
            f"rail_mv={res.rail_mv}|stage={res.next_stage}|"
            f"fault=0x{res.fault_mask:08x}|d2={res.committed_d2_count}|"
            f"entropy_rj={res.entropy_rj_total}|prev={self.tip_hex}"
        )
        digest_hex = hashlib.sha256(payload.encode("utf-8")).hexdigest()
        line = f"{payload}|hash={digest_hex}\n".encode("utf-8")
        fd = os.open(str(self.path), os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o644)
        try:
            written = os.write(fd, line)
            if written != len(line):
                raise OSError("Incomplete witness write")
            os.fsync(fd)
        finally:
            os.close(fd)
        self.seq = next_seq
        self.tip_hex = digest_hex
        self._history_guard.append(digest_hex)
        return digest_hex

    @staticmethod
    def verify_file(path: Path) -> int:
        expected_prev = "0" * 64
        expected_seq = 1
        raw_lines = path.read_text(encoding="utf-8").splitlines()
        for raw in raw_lines:
            if not raw.strip():
                continue
            if "|hash=" not in raw:
                raise ValueError("Missing hash delimiter in witness record")
            payload, rec_hash = raw.rsplit("|hash=", 1)
            if len(rec_hash) != 64:
                raise ValueError("Malformed SHA-256 hex digest")
            if not payload.startswith(f"seq={expected_seq}|"):
                raise ValueError(f"Sequence discontinuity at seq={expected_seq}")
            if not payload.endswith(f"|prev={expected_prev}"):
                raise ValueError(f"Broken hash chain at seq={expected_seq}")
            calc = hashlib.sha256(payload.encode("utf-8")).hexdigest()
            if calc != rec_hash:
                raise ValueError(f"Tampered witness record at seq={expected_seq}")
            expected_prev = calc
            expected_seq += 1
        return expected_seq - 1
