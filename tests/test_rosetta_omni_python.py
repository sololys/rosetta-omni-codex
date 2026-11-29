#!/usr/bin/env python3
"""
Unit & Boundary Tests for Python Rosetta-OMNI-Codex Kernel & Software WAL
=========================================================================
"""

from __future__ import annotations

from dataclasses import replace
from pathlib import Path
import sys
import tempfile
import unittest

REPO_ROOT = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from engines.rosetta_omni_codex import (  # noqa: E402
    DOM_D2_IRREVERSIBLE,
    FAULT_ANTI_ETOR_AUTH_COLLAPSE,
    FAULT_ANTI_REVERSIBLE_VIOLATION,
    FAULT_INVALID_ENVELOPE,
    FAULT_ROSETTA3_TRANSPORTAL_BREACH,
    HOLD_AWAITING_CARE_VECTORS,
    OP_ETOR_COMMIT,
    OP_FORWARD_COMPENSATE,
    OP_NEW_EPOCH,
    OP_ROSETTA_STEP,
    ROSETTA_COMMIT_AUTHORITY,
    ROSETTA_PHYSICAL_AUTHORITY,
    RosettaOmniFrame,
    RosettaOmniState,
    STAGE_COMMITTED,
    STAGE_ESTIMATE,
    STAGE_RAW,
    STAGE_STRUCT,
    STAGE_VIABILITY,
    SoftwareWitnessWAL,
    VERDICT_HOLD,
    VERDICT_KILL,
    VERDICT_OPEN,
    moreau_deadzone,
    pi_care_violated,
    rosetta_membrane_evaluate,
    rosetta_omni_step,
)


class TestRosettaOmniPython(unittest.TestCase):
    def test_rosetta_non_authority_constants_and_membrane(self) -> None:
        self.assertEqual(ROSETTA_PHYSICAL_AUTHORITY, 0)
        self.assertEqual(ROSETTA_COMMIT_AUTHORITY, 0)
        st = RosettaOmniState(stage=STAGE_VIABILITY)
        fr = RosettaOmniFrame(op_kind=OP_ROSETTA_STEP, target_stage=STAGE_COMMITTED)
        out = rosetta_membrane_evaluate(st, fr)
        self.assertEqual(out.next_stage, STAGE_VIABILITY)
        self.assertEqual(out.rosetta_ready, 1)

    def test_pi_care_orthogonal_antiparallel_and_clone_cases(self) -> None:
        # Orthogonal 90-degree counter-throw passes cleanly
        violated_orth, nz_orth = pi_care_violated((100, 0, 0), (0, 100, 0))
        self.assertFalse(violated_orth)
        self.assertTrue(nz_orth)

        # Antiparallel 180-degree pushback passes cleanly
        violated_anti, nz_anti = pi_care_violated((100, 0, 0), (-100, 0, 0))
        self.assertFalse(violated_anti)
        self.assertTrue(nz_anti)

        # Scaled collinear sycophantic echo fails
        violated_echo, nz_echo = pi_care_violated((100, 0, 0), (136, 0, 0))
        self.assertTrue(violated_echo)
        self.assertTrue(nz_echo)

        # Zero rest vector returns both_nonzero == False (never false KILL)
        violated_zero, nz_zero = pi_care_violated((0, 0, 0), (0, 0, 0))
        self.assertFalse(violated_zero)
        self.assertFalse(nz_zero)

    def test_care_field_brittleness_vs_macro_excursion(self) -> None:
        # Sub-threshold jitter absorbed
        self.assertEqual(moreau_deadzone(4, 5), 0)
        self.assertEqual(moreau_deadzone(-5, 5), 0)
        # Macro excursion transmitted faithfully beyond deadzone
        self.assertEqual(moreau_deadzone(12, 5), 7)
        self.assertEqual(moreau_deadzone(-12, 5), -7)

    def test_zero_care_vectors_hold_without_false_kill_at_commit(self) -> None:
        st = RosettaOmniState(stage=STAGE_VIABILITY, prev_cycle=5)
        fr = RosettaOmniFrame(
            op_kind=OP_ETOR_COMMIT,
            target_stage=STAGE_COMMITTED,
            cycle_now=10,
            l01_responsibility_seal=0xABCD,
            source_vec=(0, 0, 0),
            mirror_vec=(0, 100, 0),
        )
        res = rosetta_omni_step(st, fr)
        self.assertEqual(res.verdict, VERDICT_HOLD)
        self.assertEqual(res.rail_mv, 0)
        self.assertTrue(res.fault_mask & HOLD_AWAITING_CARE_VECTORS)

    def test_new_epoch_and_zero_entropy_compensation_guard(self) -> None:
        st = RosettaOmniState()
        dig = 0xCAFEBABE12345678
        for cyc, tgt in ((1, STAGE_ESTIMATE), (2, STAGE_STRUCT), (3, STAGE_VIABILITY)):
            res = rosetta_omni_step(st, RosettaOmniFrame(cycle_now=cyc, target_stage=tgt))
            self.assertEqual(res.verdict, VERDICT_HOLD)

        commit_fr = RosettaOmniFrame(
            op_kind=OP_ETOR_COMMIT,
            target_stage=STAGE_COMMITTED,
            claimed_domain=DOM_D2_IRREVERSIBLE,
            delta_s_irreversible_rj=500,
            l01_responsibility_seal=0x99,
            cycle_now=4,
            hpis_ack=1,
            hpis_exec_word=dig,
            witness_logged_word=dig,
        )
        res_open = rosetta_omni_step(st, commit_fr)
        self.assertEqual(res_open.verdict, VERDICT_OPEN)
        self.assertEqual(res_open.rail_mv, 5000)

        # Lawful OP_NEW_EPOCH returns to STAGE_RAW while keeping D2 count == 1
        res_ep = rosetta_omni_step(
            st,
            RosettaOmniFrame(op_kind=OP_NEW_EPOCH, target_stage=STAGE_RAW, cycle_now=5),
        )
        self.assertEqual(res_ep.verdict, VERDICT_HOLD)
        self.assertEqual(res_ep.next_stage, STAGE_RAW)
        self.assertEqual(res_ep.epoch_seq, 1)
        self.assertEqual(res_ep.committed_d2_count, 1)

        # Fake zero-entropy forward compensation is rejected as ANTI_REVERSIBLE_VIOLATION
        st2 = RosettaOmniState(stage=STAGE_COMMITTED, committed_d2_count=1, prev_cycle=10)
        bad_comp = replace(commit_fr, op_kind=OP_FORWARD_COMPENSATE, delta_s_irreversible_rj=0, cycle_now=11)
        res_bad = rosetta_omni_step(st2, bad_comp)
        self.assertEqual(res_bad.verdict, VERDICT_KILL)
        self.assertTrue(res_bad.fault_mask & FAULT_ANTI_REVERSIBLE_VIOLATION)

    def test_phantom_hpis_during_hold_triggers_rosetta3_kill(self) -> None:
        st = RosettaOmniState()
        fr = RosettaOmniFrame(cycle_now=1, target_stage=STAGE_ESTIMATE, hpis_ack=1)
        res = rosetta_omni_step(st, fr)
        self.assertEqual(res.verdict, VERDICT_KILL)
        self.assertTrue(res.fault_mask & FAULT_ROSETTA3_TRANSPORTAL_BREACH)

    def test_invalid_envelope_and_forced_enable_kills(self) -> None:
        st = RosettaOmniState()
        fr = RosettaOmniFrame(cycle_now=1, care_c=-1, requested_enable=1)
        res = rosetta_omni_step(st, fr)
        self.assertEqual(res.verdict, VERDICT_KILL)
        self.assertTrue(res.fault_mask & FAULT_INVALID_ENVELOPE)
        self.assertTrue(res.fault_mask & FAULT_ANTI_ETOR_AUTH_COLLAPSE)

    def test_software_witness_wal_hash_chain_and_tamper_rejection(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            wal_file = Path(tmp) / "witness.wal"
            wal = SoftwareWitnessWAL(path=wal_file)
            st = RosettaOmniState()
            r1 = rosetta_omni_step(st, RosettaOmniFrame(cycle_now=1, target_stage=STAGE_ESTIMATE))
            r2 = rosetta_omni_step(st, RosettaOmniFrame(cycle_now=2, target_stage=STAGE_STRUCT))
            h1 = wal.append(1, r1)
            h2 = wal.append(2, r2)
            self.assertEqual(len(h1), 64)
            self.assertNotEqual(h1, h2)
            self.assertEqual(SoftwareWitnessWAL.verify_file(wal_file), 2)

            # Corrupt record and verify deterministic ValueError
            tampered = wal_file.read_text(encoding="utf-8").replace("stage=1", "stage=2", 1)
            wal_file.write_text(tampered, encoding="utf-8")
            with self.assertRaises(ValueError):
                SoftwareWitnessWAL.verify_file(wal_file)


if __name__ == "__main__":
    unittest.main(verbosity=2)
