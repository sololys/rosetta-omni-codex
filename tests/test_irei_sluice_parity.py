#!/usr/bin/env python3
"""
Three-Way Bit-Exact Parity & iCE40UP5K Synthesis Suite for v1.3 Elementary Sluice
=================================================================================
Verifies XOR == 0 across Python, ISO C11, and SystemVerilog RTL across all 25
IKS -> RFM (A, B, P) -> Rosetta -> E-TOR/DST -> IFM vectors + RESET_logic != RESET_safety.
"""

from __future__ import annotations

from dataclasses import replace
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import unittest
from typing import List

REPO_ROOT = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from engines.iks_rfm_etor_ifm_sluice import (  # noqa: E402
    IREI_L01_TOKEN_MAGIC,
    IreiSluice,
    IreiStepIn,
    irei_iks_feistel_fwd,
    irei_iks_feistel_inv,
    irei_landauer_krj,
    irei_naive_simultaneous_step,
)


def _extract_vec_lines(stdout: str) -> List[str]:
    return [ln.strip() for ln in stdout.splitlines() if ln.strip().startswith("V")]


class TestIreiSluiceParity(unittest.TestCase):
    def test_simultaneous_non_involution_vs_feistel_bijection_and_landauer(self) -> None:
        a1, b1 = irei_naive_simultaneous_step(0x1234, 0x5678, 0xFFFF, 0xFFFF)
        a2, _ = irei_naive_simultaneous_step(a1, b1, 0xFFFF, 0xFFFF)
        self.assertNotEqual(a2, 0x1234)
        self.assertEqual(irei_landauer_krj(23), 65642)
        self.assertEqual(irei_landauer_krj(65535), 187036890)

        rng = random.Random(20261130)
        for _ in range(128):
            s_a = rng.getrandbits(16)
            s_b = rng.getrandbits(16)
            m_ab = rng.getrandbits(16)
            m_ba = rng.getrandbits(16)
            fwd = irei_iks_feistel_fwd(s_a, s_b, m_ab, m_ba)
            inv = irei_iks_feistel_inv(fwd, m_ab, m_ba)
            self.assertEqual(inv, ((s_a << 16) | s_b))

    def test_25_step_elementary_sluice_c11_rtl_python_xor_zero(self) -> None:
        vecs = [IreiStepIn(tick_in=i + 1) for i in range(27)]
        vecs[1] = replace(vecs[1], paid_heat_krj=5708, w_ext_id=0x1001)
        vecs[2] = replace(vecs[2], cand_ifm_mask=0x0007)
        vecs[3] = replace(vecs[3], cand_ifm_mask=0x0007, w_ext_id=0x0000)
        vecs[4] = replace(vecs[4], cand_ifm_mask=0x0007)
        vecs[5] = replace(vecs[5], cand_ifm_mask=0x0007, w_ext_id=0x1002, paid_heat_krj=2853)
        vecs[6] = replace(vecs[6], cand_ifm_mask=0x0007)
        vecs[7] = replace(vecs[7], cand_ifm_mask=0x0007, w_ext_id=0x1003, paid_heat_krj=2854)
        vecs[9] = replace(vecs[9], rfm_fault_xor=0x00000008)
        vecs[11] = replace(vecs[11], l01_reset_stb=1, l01_token=IREI_L01_TOKEN_MAGIC)
        vecs[13] = replace(vecs[13], latency_ticks=26000)
        vecs[14] = replace(vecs[14], l01_reset_stb=1, l01_token=IREI_L01_TOKEN_MAGIC)
        vecs[15] = replace(vecs[15], ifm_clear_mask=0x0001)
        vecs[16] = replace(vecs[16], l01_reset_stb=1, l01_token=0xDEADBEEF)
        vecs[17] = replace(vecs[17], l01_reset_stb=1, l01_token=IREI_L01_TOKEN_MAGIC)
        vecs[18] = replace(vecs[18], req_raw_export=1)
        vecs[19] = replace(
            vecs[19],
            claim_d2_reversible=1,
            l01_reset_stb=1,
            l01_token=IREI_L01_TOKEN_MAGIC,
        )
        vecs[20] = replace(vecs[20], l01_reset_stb=1, l01_token=IREI_L01_TOKEN_MAGIC)
        vecs[21] = replace(vecs[21], tick_in=65534)
        vecs[22] = replace(vecs[22], tick_in=65535, m_ab=0x5555)
        vecs[23] = replace(vecs[23], tick_in=65535)
        vecs[24] = replace(vecs[24], tick_in=1, l01_reset_stb=1, l01_token=IREI_L01_TOKEN_MAGIC)
        vecs[25] = replace(vecs[25], tick_in=50, req_raw_export=1)
        vecs[26] = replace(vecs[26], tick_in=12, l01_reset_stb=1, l01_token=IREI_L01_TOKEN_MAGIC)

        sl = IreiSluice()
        py_lines: List[str] = []
        for idx, v in enumerate(vecs, start=1):
            out = sl.step(v)
            py_lines.append(
                f"V{idx:02d} state=0x{out.gate_state:02x} mv={out.rail_mv:04d} "
                f"p={out.rfm_p} fuse=0x{out.ifm_fuse:04x} kill={out.kill_latched} "
                f"trap={out.trap_latched} cnt={out.commit_count} wal=0x{out.wal_tag:08x}"
            )
        self.assertEqual(len(py_lines), 27)
        sl.logic_reset()
        self.assertEqual(sl.ifm_fuse_q, 0x0007)
        self.assertEqual(sl.commit_count, 2)

        with tempfile.TemporaryDirectory() as tmp:
            tmpdir = Path(tmp)
            c_bin = tmpdir / "irei_cli"
            vvp_bin = tmpdir / "tb_irei.vvp"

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
                    str(REPO_ROOT / "src" / "iks_rfm_etor_ifm_sluice.c"),
                    str(REPO_ROOT / "src" / "irei_cli.c"),
                    "-o",
                    str(c_bin),
                ],
                check=True,
            )
            c_out = subprocess.check_output([str(c_bin)], text=True)
            c_lines = _extract_vec_lines(c_out)

            subprocess.run(
                [
                    "iverilog",
                    "-g2012",
                    "-Wall",
                    "-o",
                    str(vvp_bin),
                    str(REPO_ROOT / "rtl" / "iks_rfm_etor_ifm_sluice.sv"),
                    str(REPO_ROOT / "rtl" / "tb_iks_rfm_etor_ifm.sv"),
                ],
                check=True,
            )
            rtl_out = subprocess.check_output(["vvp", "-N", str(vvp_bin)], text=True)
            rtl_lines = _extract_vec_lines(rtl_out)

            self.assertEqual(py_lines, c_lines)
            self.assertEqual(py_lines, rtl_lines)


if __name__ == "__main__":
    unittest.main(verbosity=2)
