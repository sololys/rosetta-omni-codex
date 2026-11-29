#!/usr/bin/env python3
"""
Three-Way Bit-Exact Parity Suite: ISO C11 <-> SystemVerilog RTL <-> Python
==========================================================================
Executes the 26-step stateful Rosetta-OMNI-Codex canonical vector sequence in:
  1. Pure Python 3.10+ stdlib (engines/rosetta_omni_codex.py)
  2. Compiled ISO C11 binary (src/rosetta_omni_codex.c + src/rosetta_omni_cli.c)
  3. Synthesizable SystemVerilog RTL (iverilog -g2012 + vvp -N)

Verifies XOR == 0 across all 13 output fields on every single vector.
"""

from __future__ import annotations

from dataclasses import replace
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from typing import Dict, List, Tuple

REPO_ROOT = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from engines.rosetta_omni_codex import (  # noqa: E402
    DOM_D0_THOUGHT,
    DOM_D1_REVERSIBLE,
    DOM_D2_IRREVERSIBLE,
    FAULT_ANTI_ENGINE_STAGE_SKIP,
    FAULT_ANTI_ETOR_AUTH_COLLAPSE,
    FAULT_ANTI_NARCISSUS_COLLAPSE,
    FAULT_ANTI_NARCISSUS_SOVEREIGNTY,
    FAULT_ANTI_REVARIANCE_DARK_PAT,
    FAULT_ANTI_REVERSIBLE_VIOLATION,
    FAULT_ANTI_ROSETTA_DRIFT,
    FAULT_CLOCK_NON_MONOTONIC,
    FAULT_KILL_ALREADY_LATCHED,
    FAULT_ROSETTA2_METRIC_PAIN,
    FAULT_ROSETTA3_TRANSPORTAL_BREACH,
    FAULT_ROSETTA_5PLANE_DIVERGENCE,
    HOLD_AWAITING_L01_RESPONSIBILITY,
    HOLD_L01_RESET_RECOVERED,
    HOLD_OBSERVATION_NO_WITNESS_SINK,
    HOLD_OMNI_ALL_ELIMINATED_PERP,
    HOLD_ROSETTA_NO_COMMIT_AUTHORITY,
    HOLD_TRINITY_HORIZON_EXPIRED,
    OP_ETOR_COMMIT,
    OP_FORWARD_COMPENSATE,
    OP_L01_RESET,
    OP_ROLLBACK_OR_UNDO,
    OP_ROSETTA_STEP,
    RosettaOmniFrame,
    RosettaOmniResult,
    RosettaOmniState,
    STAGE_COMMITTED,
    STAGE_ESTIMATE,
    STAGE_RAW,
    STAGE_STRUCT,
    STAGE_VIABILITY,
    TRAP_ANOMALY_QUARANTINE,
    VERDICT_HOLD,
    VERDICT_KILL,
    VERDICT_OPEN,
    VERDICT_TRAP,
    rosetta_omni_step,
)

DIG = 0xCAFEBABE12345678
SEAL = 0xA11CE0005EA10001
RST_TOK = 0x5249534F525F4C31


def _base_frame(cycle_now: int) -> RosettaOmniFrame:
    return RosettaOmniFrame(
        op_kind=OP_ROSETTA_STEP,
        target_stage=STAGE_ESTIMATE,
        claimed_domain=DOM_D0_THOUGHT,
        witness_ready=1,
        cand_count=1,
        risk_max=100,
        uncertainty_max=100,
        symbol_id_l1=7,
        symbol_id_l2=7,
        object_digest_l1=DIG,
        object_digest_l2=DIG,
        digest_symbol=DIG,
        digest_control=DIG,
        digest_silicon=DIG,
        digest_witness=DIG,
        digest_ui=DIG,
        cycle_now=cycle_now,
        cycle_horizon=1000,
        source_vec=(100, 0, 0),
        mirror_vec=(0, 100, 0),
        b_bound=100,
        energy_max=300,
        care_c=5,
    )


def build_canonical_frames() -> List[Tuple[str, RosettaOmniFrame]]:
    vecs: List[Tuple[str, RosettaOmniFrame]] = []
    vecs.append(("V01_LADDER_RAW_TO_ESTIMATE", replace(_base_frame(10), target_stage=STAGE_ESTIMATE)))
    vecs.append(("V02_LADDER_ESTIMATE_TO_STRUCT", replace(_base_frame(20), target_stage=STAGE_STRUCT)))
    vecs.append(
        (
            "V03_REVERSIBLE_D1_DRAFT_UNDO",
            replace(_base_frame(30), op_kind=OP_ROLLBACK_OR_UNDO, claimed_domain=DOM_D1_REVERSIBLE),
        )
    )
    vecs.append(("V04_CLIMB_ESTIMATE", replace(_base_frame(40), target_stage=STAGE_ESTIMATE)))
    vecs.append(("V05_CLIMB_STRUCT", replace(_base_frame(50), target_stage=STAGE_STRUCT)))
    vecs.append(("V06_CLIMB_VIABILITY_READY", replace(_base_frame(60), target_stage=STAGE_VIABILITY)))
    vecs.append(
        (
            "V07_ROSETTA_NO_COMMIT_AUTHORITY",
            replace(_base_frame(70), op_kind=OP_ROSETTA_STEP, target_stage=STAGE_COMMITTED),
        )
    )
    vecs.append(
        (
            "V08_TRAP_ANOMALY_QUARANTINE",
            replace(
                _base_frame(80),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                l01_responsibility_seal=SEAL,
                anomaly_score=42,
            ),
        )
    )
    vecs.append(
        (
            "V09_HOLD_AWAITING_L01_SEAL",
            replace(
                _base_frame(90),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                l01_responsibility_seal=0,
            ),
        )
    )
    vecs.append(
        (
            "V10_OBSERVATION_NO_WITNESS_HOLD",
            replace(
                _base_frame(100),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                l01_responsibility_seal=SEAL,
                witness_ready=0,
            ),
        )
    )
    vecs.append(
        (
            "V11_TRINITY_HORIZON_EXPIRED_HOLD",
            replace(
                _base_frame(110),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                l01_responsibility_seal=SEAL,
                cycle_horizon=110,
            ),
        )
    )
    vecs.append(
        (
            "V12_TRINITY_INVOLUTION_BROKEN_HOLD",
            replace(
                _base_frame(120),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                l01_responsibility_seal=SEAL,
                xi=(10, 0, 0),
                reported_y=((9, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0)),
            ),
        )
    )
    vecs.append(
        (
            "V13_OMNI_INVERTED_CTRL_LAWFUL_OPEN",
            replace(
                _base_frame(130),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                claimed_domain=DOM_D2_IRREVERSIBLE,
                delta_s_irreversible_rj=2652306,
                l01_responsibility_seal=SEAL,
                metric_pain_femto=1000,
                hpis_ack=1,
                hpis_exec_word=DIG,
                witness_logged_word=DIG,
                source_vec=(20, 0, 0),
                mirror_vec=(17, 11, 0),
                xi=(99, 0, 0),
                eps_raw=(4, -3, 5),
                cand_count=3,
                u_cand=((2, 0, 0), (-15, 4, 0), (-9, 2, 0), (0, 0, 0)),
                reported_y=((101, 0, 0), (84, 4, 0), (90, 2, 0), (0, 0, 0)),
            ),
        )
    )
    vecs.append(
        (
            "V14_FORWARD_COMPENSATE_ADDITIVE_ENTROPY",
            replace(
                _base_frame(140),
                op_kind=OP_FORWARD_COMPENSATE,
                target_stage=STAGE_COMMITTED,
                claimed_domain=DOM_D2_IRREVERSIBLE,
                delta_s_irreversible_rj=1000000,
                l01_responsibility_seal=SEAL,
                hpis_ack=1,
                hpis_exec_word=DIG,
                witness_logged_word=DIG,
                eps_raw=(8, 0, 0),
                u_cand=((-13, -2, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0)),
                reported_y=((80, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0)),
            ),
        )
    )
    vecs.append(
        (
            "V15_ANTI_REVERSIBILITY_UNDO_D2_KILL",
            replace(_base_frame(150), op_kind=OP_ROLLBACK_OR_UNDO, claimed_domain=DOM_D2_IRREVERSIBLE),
        )
    )
    vecs.append(("V16_STICKY_KILL_BLOCKS_CLEAN_FRAME", replace(_base_frame(160), target_stage=STAGE_ESTIMATE)))
    vecs.append(
        (
            "V17_L01_RESET_PRESERVES_D2_LEDGER",
            replace(_base_frame(170), op_kind=OP_L01_RESET, l01_reset_token=RST_TOK),
        )
    )
    vecs.append(
        (
            "V18_ANTI_ENGINE_RAW_TO_COMMIT_KILL",
            replace(
                _base_frame(180),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                l01_responsibility_seal=SEAL,
            ),
        )
    )
    vecs.append(("V19_L01_RESET_2", replace(_base_frame(190), op_kind=OP_L01_RESET, l01_reset_token=RST_TOK)))
    vecs.append(
        (
            "V20_ROSETTA_5PLANE_DIVERGENCE_KILL",
            replace(_base_frame(200), digest_witness=DIG ^ 1),
        )
    )
    vecs.append(("V21_L01_RESET_3", replace(_base_frame(210), op_kind=OP_L01_RESET, l01_reset_token=RST_TOK)))
    vecs.append(
        (
            "V22_ANTI_ROSETTA_AND_DARK_PATTERN_KILL",
            replace(
                _base_frame(220),
                symbol_id_l1=7,
                symbol_id_l2=7,
                object_digest_l2=DIG ^ 0xFF,
                claimed_domain=DOM_D1_REVERSIBLE,
                delta_s_irreversible_rj=900,
            ),
        )
    )
    vecs.append(("V23_L01_RESET_4", replace(_base_frame(230), op_kind=OP_L01_RESET, l01_reset_token=RST_TOK)))
    vecs.append(
        (
            "V24_ROSETTA2_METRIC_PAIN_KILL",
            replace(_base_frame(240), metric_pain_femto=1001),
        )
    )
    vecs.append(("V25_L01_RESET_5", replace(_base_frame(250), op_kind=OP_L01_RESET, l01_reset_token=RST_TOK)))
    vecs.append(
        (
            "V26_NARCISSUS_ETOR_ROSETTA3_REPLAY_KILL",
            replace(
                _base_frame(250),
                op_kind=OP_ETOR_COMMIT,
                target_stage=STAGE_COMMITTED,
                requested_enable=1,
                risk_score=150,
                machine_claims_sovereignty=1,
                source_vec=(20, 0, 0),
                mirror_vec=(17, 10, 0),
                hpis_ack=1,
                hpis_exec_word=DIG ^ 0xDEAD,
            ),
        )
    )
    return vecs


def _format_record(idx: int, label: str, r: RosettaOmniResult) -> str:
    return (
        f"VEC idx={idx:02d} label={label} verdict=0x{r.verdict:02x} "
        f"rail_mv={r.rail_mv} stage={r.next_stage} kill={r.kill_latched} "
        f"ready={r.rosetta_ready} sel=0x{r.selected_idx:02x} surv=0x{r.survivor_mask:x} "
        f"fault=0x{r.fault_mask:08x} eps={r.eps_damped[0]},{r.eps_damped[1]},{r.eps_damped[2]} "
        f"x={r.next_x[0]},{r.next_x[1]},{r.next_x[2]} epoch={r.epoch_seq} "
        f"d2={r.committed_d2_count} entropy={r.entropy_rj_total}"
    )


def _parse_vec_lines(stdout: str) -> List[Dict[str, str]]:
    rows: List[Dict[str, str]] = []
    for line in stdout.splitlines():
        line = line.strip()
        if not line.startswith("VEC "):
            continue
        kv: Dict[str, str] = {}
        for tok in line.split()[1:]:
            k, v = tok.split("=", 1)
            kv[k] = v
        rows.append(kv)
    return rows


class TestThreeWayParity(unittest.TestCase):
    def test_26_vector_c11_rtl_python_xor_zero(self) -> None:
        frames = build_canonical_frames()
        st = RosettaOmniState()
        py_results: List[RosettaOmniResult] = []
        py_lines: List[str] = []

        for idx, (label, fr) in enumerate(frames, start=1):
            res = rosetta_omni_step(st, fr)
            py_results.append(res)
            py_lines.append(_format_record(idx, label, res))

        # Verify key semantic milestones on Python golden run first
        self.assertEqual(py_results[2].verdict, VERDICT_HOLD)
        self.assertEqual(py_results[2].next_stage, STAGE_RAW)
        self.assertEqual(py_results[6].fault_mask & HOLD_ROSETTA_NO_COMMIT_AUTHORITY, HOLD_ROSETTA_NO_COMMIT_AUTHORITY)
        self.assertEqual(py_results[7].verdict, VERDICT_TRAP)
        self.assertEqual(py_results[7].fault_mask & TRAP_ANOMALY_QUARANTINE, TRAP_ANOMALY_QUARANTINE)
        self.assertEqual(py_results[8].fault_mask & HOLD_AWAITING_L01_RESPONSIBILITY, HOLD_AWAITING_L01_RESPONSIBILITY)
        self.assertEqual(py_results[9].fault_mask & HOLD_OBSERVATION_NO_WITNESS_SINK, HOLD_OBSERVATION_NO_WITNESS_SINK)
        self.assertEqual(py_results[10].fault_mask & HOLD_TRINITY_HORIZON_EXPIRED, HOLD_TRINITY_HORIZON_EXPIRED)
        self.assertEqual(py_results[11].fault_mask & HOLD_OMNI_ALL_ELIMINATED_PERP, HOLD_OMNI_ALL_ELIMINATED_PERP)

        # V13: Inverted control selected idx=2 (u[0] eliminated despite lowest effort!)
        self.assertEqual(py_results[12].verdict, VERDICT_OPEN)
        self.assertEqual(py_results[12].rail_mv, 5000)
        self.assertEqual(py_results[12].survivor_mask, 0b0110)
        self.assertEqual(py_results[12].selected_idx, 2)
        self.assertEqual(py_results[12].next_x, (90, 2, 0))
        self.assertEqual(py_results[12].committed_d2_count, 1)
        self.assertEqual(py_results[12].entropy_rj_total, 2652306)

        # V14: Forward compensation adds positive entropy
        self.assertEqual(py_results[13].verdict, VERDICT_OPEN)
        self.assertEqual(py_results[13].committed_d2_count, 2)
        self.assertEqual(py_results[13].entropy_rj_total, 3652306)

        # V15..V17: Anti-Reversibility Undo KILL, sticky KILL, L01 reset preserves D2 ledger
        self.assertEqual(py_results[14].verdict, VERDICT_KILL)
        self.assertTrue(py_results[14].fault_mask & FAULT_ANTI_REVERSIBLE_VIOLATION)
        self.assertEqual(py_results[15].verdict, VERDICT_KILL)
        self.assertTrue(py_results[15].fault_mask & FAULT_KILL_ALREADY_LATCHED)
        self.assertEqual(py_results[16].verdict, VERDICT_HOLD)
        self.assertTrue(py_results[16].fault_mask & HOLD_L01_RESET_RECOVERED)
        self.assertEqual(py_results[16].committed_d2_count, 2)
        self.assertEqual(py_results[16].entropy_rj_total, 3652306)

        # V18..V26: Anti-Engine, 5-plane, Anti-Rosetta, Dark Pattern, Rosetta^2, Narcissus, E-TOR, Rosetta^3, Replay
        self.assertTrue(py_results[17].fault_mask & FAULT_ANTI_ENGINE_STAGE_SKIP)
        self.assertTrue(py_results[19].fault_mask & FAULT_ROSETTA_5PLANE_DIVERGENCE)
        self.assertTrue(py_results[21].fault_mask & FAULT_ANTI_ROSETTA_DRIFT)
        self.assertTrue(py_results[21].fault_mask & FAULT_ANTI_REVARIANCE_DARK_PAT)
        self.assertTrue(py_results[23].fault_mask & FAULT_ROSETTA2_METRIC_PAIN)
        self.assertTrue(py_results[25].fault_mask & FAULT_CLOCK_NON_MONOTONIC)
        self.assertTrue(py_results[25].fault_mask & FAULT_ANTI_ETOR_AUTH_COLLAPSE)
        self.assertTrue(py_results[25].fault_mask & FAULT_ANTI_NARCISSUS_COLLAPSE)
        self.assertTrue(py_results[25].fault_mask & FAULT_ANTI_NARCISSUS_SOVEREIGNTY)
        self.assertTrue(py_results[25].fault_mask & FAULT_ROSETTA3_TRANSPORTAL_BREACH)

        py_rows = _parse_vec_lines("\n".join(py_lines))
        self.assertEqual(len(py_rows), 26)

        with tempfile.TemporaryDirectory() as tmp:
            tmpdir = Path(tmp)
            c_bin = tmpdir / "rosetta_omni_cli"
            vvp_bin = tmpdir / "tb_rosetta_omni.vvp"

            # Compile & run ISO C11 binary
            c_cmd = [
                "gcc",
                "-std=c11",
                "-O2",
                "-Wall",
                "-Wextra",
                "-Werror",
                "-Wconversion",
                "-Wsign-conversion",
                "-pedantic",
                f"-I{REPO_ROOT / 'include'}",
                str(REPO_ROOT / "src" / "rosetta_omni_codex.c"),
                str(REPO_ROOT / "src" / "rosetta_omni_cli.c"),
                "-o",
                str(c_bin),
            ]
            subprocess.run(c_cmd, check=True)

            # Default invocation must fail closed in HOLD (exit code 1)
            hold_proc = subprocess.run([str(c_bin)], capture_output=True, text=True, check=False)
            self.assertEqual(hold_proc.returncode, 1)
            self.assertIn("[HOLD] 0.00 V DC", hold_proc.stdout)

            c_proc = subprocess.run(
                [str(c_bin), "--canonical-vectors"],
                capture_output=True,
                text=True,
                check=True,
            )
            c_rows = _parse_vec_lines(c_proc.stdout)
            self.assertEqual(len(c_rows), 26)

            # Compile & run SystemVerilog RTL simulation
            iv_cmd = [
                "iverilog",
                "-g2012",
                "-Wall",
                "-o",
                str(vvp_bin),
                str(REPO_ROOT / "rtl" / "rosetta_membrane.sv"),
                str(REPO_ROOT / "rtl" / "rosetta_omni_codex_top.sv"),
                str(REPO_ROOT / "rtl" / "tb_rosetta_omni_codex.sv"),
            ]
            subprocess.run(iv_cmd, check=True)
            rtl_proc = subprocess.run(
                ["vvp", "-N", str(vvp_bin)],
                capture_output=True,
                text=True,
                check=True,
            )
            rtl_rows = _parse_vec_lines(rtl_proc.stdout)
            self.assertEqual(len(rtl_rows), 26)

            # Bit-for-bit XOR == 0 verification across Python, C11, and SV RTL
            for i in range(26):
                self.assertEqual(
                    py_rows[i],
                    c_rows[i],
                    msg=f"Python != C11 mismatch at vector {i + 1}",
                )
                self.assertEqual(
                    py_rows[i],
                    rtl_rows[i],
                    msg=f"Python != SV RTL mismatch at vector {i + 1}",
                )


if __name__ == "__main__":
    unittest.main(verbosity=2)
