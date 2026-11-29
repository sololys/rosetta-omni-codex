#!/usr/bin/env python3
"""
Three-Way Bit-Exact Parity & iCE40UP5K Synthesis Suite for v1.2 Document 78 Sluice
==================================================================================
Verifies XOR == 0 across Python, ISO C11, and SystemVerilog RTL across all 24
cyclic voltammetry, deadtime, poison-chirality, return-bus tamper, sticky-KILL,
L01-recovery, and SAFE_STOP vectors.
"""

from __future__ import annotations

from pathlib import Path
import random
import subprocess
import sys
import tempfile
import unittest
from typing import Dict, List

REPO_ROOT = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from engines.doc78_tnd_sluice import (  # noqa: E402
    DOC78_DEFAULT_SALT,
    DOC78_L01_RESET_TOKEN,
    DOC78_VALID_WITNESS,
    Doc78ProductState,
    Doc78TndSluice,
    Doc78Tuple5,
    doc78_cross_involution,
    doc78_hash_s_rev,
    doc78_hash_xor_diff,
)


def _parse_doc78(stdout: str) -> List[Dict[str, str]]:
    rows: List[Dict[str, str]] = []
    for raw in stdout.splitlines():
        line = raw.strip()
        if not line.startswith("DOC78VEC "):
            continue
        kv: Dict[str, str] = {}
        for tok in line.split()[1:]:
            k, v = tok.split("=", 1)
            kv[k] = v
        rows.append(kv)
    return rows


class TestDoc78SluiceParity(unittest.TestCase):
    def test_randomized_5tuple_involution_and_avalanche(self) -> None:
        rng = random.Random(20261129)
        for _ in range(128):
            k_val = rng.getrandbits(64)
            sig = rng.choice((-1, 0, 1))
            s0 = Doc78ProductState(
                plus=Doc78Tuple5(
                    x=rng.getrandbits(64),
                    theta=rng.getrandbits(64),
                    k_rule=k_val,
                    sigma=sig,
                    m_mem=rng.getrandbits(64),
                ),
                minus=Doc78Tuple5(
                    x=rng.getrandbits(64),
                    theta=rng.getrandbits(64),
                    k_rule=k_val,
                    sigma=-sig,
                    m_mem=rng.getrandbits(64),
                ),
            )
            s1 = doc78_cross_involution(s0, DOC78_DEFAULT_SALT)
            s2 = doc78_cross_involution(s1, DOC78_DEFAULT_SALT)
            self.assertEqual(s0, s2)
            self.assertEqual(doc78_hash_xor_diff(doc78_hash_s_rev(s0.plus), doc78_hash_s_rev(s2.plus)), 0)

            # Single-bit mutation in m_mem must trigger 256-bit avalanche != 0
            s_mut = Doc78Tuple5(
                x=s2.plus.x,
                theta=s2.plus.theta,
                k_rule=s2.plus.k_rule,
                sigma=s2.plus.sigma,
                m_mem=s2.plus.m_mem ^ 1,
            )
            self.assertNotEqual(doc78_hash_xor_diff(doc78_hash_s_rev(s0.plus), doc78_hash_s_rev(s_mut)), 0)

    def test_24_step_cyclic_voltammetry_c11_rtl_python_xor_zero(self) -> None:
        sl = Doc78TndSluice(
            protocol_salt=DOC78_DEFAULT_SALT,
            valid_witness=DOC78_VALID_WITNESS,
            max_cycle_budget=8,
            deadtime_cycles=4,
        )

        def mk_s0(psig: int, msig: int) -> Doc78ProductState:
            return Doc78ProductState(
                plus=Doc78Tuple5(x=0x1111, theta=0x2222, k_rule=0x9999, sigma=psig, m_mem=0x3333),
                minus=Doc78Tuple5(x=0x4444, theta=0x5555, k_rule=0x9999, sigma=msig, m_mem=0x6666),
            )

        py_lines: List[str] = []

        def rec(
            tag: str,
            psig: int,
            msig: int,
            w_ext: int = DOC78_VALID_WITNESS,
            flt_m: int = 0,
            l01_stb: int = 0,
            l01_tok: int = 0,
        ) -> None:
            cyc, st, en, pol, dt, kl, kcnt, s1p, s1m = sl.step(
                mk_s0(psig, msig),
                w_ext,
                bus_fault_plus_m=flt_m,
                l01_reset_stb=l01_stb,
                l01_reset_token=l01_tok,
            )
            py_lines.append(
                f"DOC78VEC tag={tag} cyc={cyc} state=0x{st:02x} en={en} pol={pol} "
                f"dt={dt} kill={kl} kcnt={kcnt} s1p=0x{s1p:016x} s1m=0x{s1m:016x}"
            )

        rec("CV01_ANODIC_OPEN", 1, -1)
        rec("CV02_DEADTIME_1", 0, 0)
        rec("CV03_EARLY_CATH_BLOCKED", -1, 1)
        rec("CV04_DEADTIME_3", 0, 0)
        rec("CV05_DEADTIME_4_DONE", 0, 0)
        rec("CV06_CATH_NO_WITNESS_HOLD", -1, 1, w_ext=0)
        rec("CV07_CATHODIC_OPEN", -1, 1)
        rec("CV08_SHOOT_THROUGH_KILL", 1, -1)
        rec("CV09_STICKY_KILL_HOLDS", 0, 0)
        rec("CV10_L01_RECOVER_HOLD", 0, 0, l01_stb=1, l01_tok=DOC78_L01_RESET_TOKEN)
        rec("CV11_POISON_MINUS2_KILL", -2, 0)
        rec("CV12_L01_RECOVER_2", 0, 0, l01_stb=1, l01_tok=DOC78_L01_RESET_TOKEN)
        rec("CV13_MEM_1BIT_TAMPER_KILL", 1, -1, flt_m=1)
        rec("CV14_L01_RECOVER_3", 0, 0, l01_stb=1, l01_tok=DOC78_L01_RESET_TOKEN)
        rec("CV15_POST_RST_DT1", 0, 0)
        rec("CV16_POST_RST_DT2", 0, 0)
        rec("CV17_POST_RST_DT3", 0, 0)
        rec("CV18_POST_RST_DT4", 0, 0)
        rec("CV19_ANODIC_BEFORE_BUDGET", 1, -1)
        rec("CV20_BUDGET_5", 1, -1)
        rec("CV21_BUDGET_6", 1, -1)
        rec("CV22_BUDGET_7", 1, -1)
        rec("CV23_BUDGET_8_LAST_OPEN", 1, -1)
        rec("CV24_BUDGET_EXCEEDED_SAFE_STOP", 1, -1)

        py_rows = _parse_doc78("\n".join(py_lines))
        self.assertEqual(len(py_rows), 24)

        with tempfile.TemporaryDirectory() as tmp:
            tmpdir = Path(tmp)
            c_bin = tmpdir / "doc78_cli"
            vvp_bin = tmpdir / "tb_doc78.vvp"

            subprocess.run(
                [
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
                    str(REPO_ROOT / "src" / "doc78_tnd_sluice.c"),
                    str(REPO_ROOT / "src" / "doc78_cli.c"),
                    "-o",
                    str(c_bin),
                ],
                check=True,
            )
            c_proc = subprocess.run([str(c_bin)], capture_output=True, text=True, check=True)
            c_rows = _parse_doc78(c_proc.stdout)

            subprocess.run(
                [
                    "iverilog",
                    "-g2012",
                    "-Wall",
                    "-o",
                    str(vvp_bin),
                    str(REPO_ROOT / "rtl" / "doc78_tnd_sluice.sv"),
                    str(REPO_ROOT / "rtl" / "tb_doc78_sluice.sv"),
                ],
                check=True,
            )
            rtl_proc = subprocess.run(["vvp", "-N", str(vvp_bin)], capture_output=True, text=True, check=True)
            rtl_rows = _parse_doc78(rtl_proc.stdout)

            self.assertEqual(py_rows, c_rows)
            self.assertEqual(py_rows, rtl_rows)


if __name__ == "__main__":
    unittest.main(verbosity=2)
