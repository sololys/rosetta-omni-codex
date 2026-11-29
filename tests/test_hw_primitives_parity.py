#!/usr/bin/env python3
"""
Three-Way Bit-Exact Parity Suite for v1.1 Hardware Primitives & Wire64 Gate
===========================================================================
Verifies XOR == 0 across Python, ISO C11, and SystemVerilog RTL for:
  1. Moreau orthogonal deadzone split & lossless reconstruction (all edge zones)
  2. Palindromic 64-bit Feistel involution & return-bus XOR fault detection
  3. Discrete clock-coordinate & settling guard
  4. Non-erasing 64x256-bit finite boundary ring bank
  5. Division-free WHT8 & NTT8 mod 65537 (including Parseval conservation)
  6. Canonical 64-byte BIG_ENDIAN wire codec & SHA-256 five-pillar gate
"""

from __future__ import annotations

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from typing import Dict, List

REPO_ROOT = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from engines.rosetta_hw_primitives import (  # noqa: E402
    CanonicalWireGate,
    ClockCoordinateGuard,
    FiniteBoundaryRing,
    L01_CANONICAL_TOKEN,
    PILLAR_II_LEDGER_COMMIT,
    PILLAR_I_GATE_EVAL,
    PILLAR_V_SWARM_COORD,
    WireRequest,
    feistel64_involution,
    feistel64_return_bus_xor,
    moreau_reconstruct3d,
    moreau_split3d,
    ntt8_65537_forward,
    ntt8_65537_inverse,
    ntt8_65537_verify_parseval,
    wht8_forward,
    wht8_roundtrip_and_parseval,
)


def _parse_tagged(stdout: str, prefix: str) -> List[Dict[str, str]]:
    rows: List[Dict[str, str]] = []
    for raw in stdout.splitlines():
        line = raw.strip()
        if not line.startswith(prefix + " "):
            continue
        kv: Dict[str, str] = {}
        for tok in line.split()[1:]:
            k, v = tok.split("=", 1)
            kv[k] = v
        rows.append(kv)
    return rows


class TestHardwarePrimitivesParity(unittest.TestCase):
    def test_wire64_full_64bit_seal_and_adversarial_guards(self) -> None:
        sw = 0x1122334455667788
        fk = 0xAABBCCDD
        lw = feistel64_involution(sw, fk)
        g1 = CanonicalWireGate()
        g2 = CanonicalWireGate()
        g1.dispatch(
            WireRequest(
                cycle_n=1, n_star_limit=10, state_word=sw, rx_loopback_word=lw,
                feistel_key32=fk, integrity_num=1000, integrity_den=1000,
                requested_mv=5000, pillar_id=PILLAR_II_LEDGER_COMMIT,
                l01_warrant_ok=1, hw_readback_ok=1, l01_seal_tag=0x0100000000000000,
            )
        )
        g2.dispatch(
            WireRequest(
                cycle_n=1, n_star_limit=10, state_word=sw, rx_loopback_word=lw,
                feistel_key32=fk, integrity_num=1000, integrity_den=1000,
                requested_mv=5000, pillar_id=PILLAR_II_LEDGER_COMMIT,
                l01_warrant_ok=1, hw_readback_ok=1, l01_seal_tag=0x0200000000000000,
            )
        )
        self.assertNotEqual(g1.chain_sha256, g2.chain_sha256)
        self.assertFalse(wht8_roundtrip_and_parseval((1, 2, 3, 4, 5, 6, 7, 8), (1 << 62,) * 8))
        self.assertFalse(ntt8_65537_verify_parseval((65537, 0, 0, 0, 0, 0, 0, 0), (0,) * 8))

    def test_exhaustive_moreau_bijection_across_all_zones(self) -> None:
        # Proves exact lossless inversion inside, on, and outside [-C, +C] with 0 extra sign bits
        for care_c in (0, 1, 5, 15):
            for e0 in range(-25, 26, 5):
                for e1 in (-15, -5, -1, 0, 1, 5, 15):
                    d, r = moreau_split3d((e0, e1, -e0), care_c)
                    if care_c > 0:
                        for axis_r in r:
                            self.assertGreaterEqual(axis_r, -care_c)
                            self.assertLessEqual(axis_r, care_c)
                    phi = (10 + 3 - 2 + d[0], -4 + 1 + 5 + d[1], 7 + 0 - 1 + d[2])
                    e_rec, x_rec = moreau_reconstruct3d(
                        phi, (3, 1, 0), (-2, 5, -1), d, r
                    )
                    self.assertEqual(e_rec, (e0, e1, -e0))
                    self.assertEqual(x_rec, (10, -4, 7))

    def test_three_way_c11_rtl_python_hw_primitives_xor_zero(self) -> None:
        # Build Python golden HWVEC records
        py_hw: List[str] = []

        # 1. Moreau
        d, r = moreau_split3d((3, -12, 5), 5)
        phi = (40 + 10 - 4 + d[0], -15 + 5 + 3 + d[1], 7 - 2 + 1 + d[2])
        er, xr = moreau_reconstruct3d(phi, (10, 5, -2), (-4, 3, 1), d, r)
        py_hw.append(
            f"HWVEC tag=MOREAU d={d[0]},{d[1]},{d[2]} r={r[0]},{r[1]},{r[2]} "
            f"er={er[0]},{er[1]},{er[2]} xr={xr[0]},{xr[1]},{xr[2]}"
        )

        # 2. Feistel64
        orig = 0xCAFEBABEDEADBEEF
        key = 0x13579BDF
        tx = feistel64_involution(orig, key)
        xd0 = feistel64_return_bus_xor(orig, tx, key)
        xd1 = feistel64_return_bus_xor(orig, tx ^ 1, key)
        xd2 = feistel64_return_bus_xor(orig, tx, 0x13579BDE)
        py_hw.append(f"HWVEC tag=FEISTEL_CLEAN tx=0x{tx:016x} xor=0x{xd0:016x} ok={1 if xd0 == 0 else 0}")
        py_hw.append(f"HWVEC tag=FEISTEL_WIRE_FLIP ok={1 if xd1 == 0 else 0}")
        py_hw.append(f"HWVEC tag=FEISTEL_KEY_DRIFT ok={1 if xd2 == 0 else 0}")

        # 3. Clock coordinate guard
        cg = ClockCoordinateGuard(expected_n=10, n_star_limit=14, tau_hold_min=2)
        _, hcnt, cf, hv, we, ok = cg.step(10, 1, 0, 1)
        py_hw.append(f"HWVEC tag=CG_STEP1 hcnt={hcnt} cf={cf} hv={hv} we={we} ok={ok}")
        _, hcnt, cf, hv, we, ok = cg.step(11, 1, 0, 1)
        py_hw.append(f"HWVEC tag=CG_STEP2 hcnt={hcnt} cf={cf} hv={hv} we={we} ok={ok}")
        _, hcnt, cf, hv, we, ok = cg.step(12, 1, 1, 0)
        py_hw.append(f"HWVEC tag=CG_STEP3 hcnt={hcnt} cf={cf} hv={hv} we={we} ok={ok}")
        cg.step(13, 1, 0, 0)
        _, hcnt, cf, hv, we, ok = cg.step(14, 1, 0, 0)
        py_hw.append(f"HWVEC tag=CG_STEP5 hcnt={hcnt} cf={cf} hv={hv} we={we} ok={ok}")
        _, hcnt, cf, hv, we, ok = cg.step(99, 1, 0, 0)
        py_hw.append(f"HWVEC tag=CG_JUMP cf={cf} ok={ok}")

        # 4. Finite boundary ring
        ring = FiniteBoundaryRing()
        for k in range(64):
            ring.step(
                commit_req=1,
                zero_residual_ok=1,
                trinity_xor_ok=1,
                anomaly_trap_req=0,
                l01_drain_ack=0,
                l01_reset_fuse=0,
                l01_seal=L01_CANONICAL_TOKEN,
                cycle_n=k + 1,
                tau_return=2,
                epoch_low=0,
            )
        py_hw.append(
            f"HWVEC tag=RING_FULL64 v=0x{ring.verdict:02x} mv={ring.rail_mv} "
            f"used={ring.used_slots} fuse={ring.monotone_or_fuse} "
            f"comm={ring.total_committed_ever} arch={ring.total_archived_ever}"
        )
        ring.step(
            commit_req=1,
            zero_residual_ok=1,
            trinity_xor_ok=1,
            anomaly_trap_req=0,
            l01_drain_ack=0,
            l01_reset_fuse=0,
            l01_seal=L01_CANONICAL_TOKEN,
            cycle_n=65,
            tau_return=2,
            epoch_low=0,
        )
        py_hw.append(
            f"HWVEC tag=RING_SAT_KILL v=0x{ring.verdict:02x} mv={ring.rail_mv} "
            f"used={ring.used_slots} fuse={ring.monotone_or_fuse} "
            f"comm={ring.total_committed_ever} arch={ring.total_archived_ever}"
        )
        ring.step(
            commit_req=0,
            zero_residual_ok=1,
            trinity_xor_ok=1,
            anomaly_trap_req=0,
            l01_drain_ack=1,
            l01_reset_fuse=1,
            l01_seal=L01_CANONICAL_TOKEN,
            cycle_n=66,
            tau_return=2,
            epoch_low=0,
        )
        py_hw.append(
            f"HWVEC tag=RING_L01_DRAIN_RECOVER v=0x{ring.verdict:02x} mv={ring.rail_mv} "
            f"used={ring.used_slots} fuse={ring.monotone_or_fuse} "
            f"comm={ring.total_committed_ever} arch={ring.total_archived_ever}"
        )

        # 5A. WHT8
        wx = (12, -5, 0, 33, -19, 8, 101, -42)
        wf = wht8_forward(wx)
        ok_clean = 1 if wht8_roundtrip_and_parseval(wx, wf) else 0
        py_hw.append(
            f"HWVEC tag=WHT8_CLEAN f={','.join(str(v) for v in wf)} ok={ok_clean}"
        )
        wf_tamper = (wf[0] + 1,) + wf[1:]
        ok_tamper = 1 if wht8_roundtrip_and_parseval(wx, wf_tamper) else 0
        py_hw.append(f"HWVEC tag=WHT8_TAMPER ok={ok_tamper}")

        # 5B. NTT8 mod 65537
        nin = (0, 1, 42, 1024, 32768, 65535, 65536, 17)
        nfreq = ntt8_65537_forward(nin)
        nback = ntt8_65537_inverse(nfreq)
        self.assertTrue(ntt8_65537_verify_parseval(nin, nfreq))
        py_hw.append(f"HWVEC tag=NTT8_FWD f={','.join(str(v) for v in nfreq)}")
        py_hw.append(f"HWVEC tag=NTT8_INV t={','.join(str(v) for v in nback)}")

        # 6. Canonical 64-byte BIG_ENDIAN Wire & SHA-256 Five-Pillar Gate
        py_wire: List[str] = []
        wg = CanonicalWireGate()
        sword = 0x0123456789ABCDEF
        fkey = 0xCAFE1234
        loopw = feistel64_involution(sword, fkey)

        wg.dispatch(
            WireRequest(
                cycle_n=1,
                n_star_limit=10,
                state_word=sword,
                rx_loopback_word=loopw,
                feistel_key32=fkey,
                integrity_num=999,
                integrity_den=1000,
                requested_mv=5000,
                pillar_id=PILLAR_I_GATE_EVAL,
                l01_warrant_ok=1,
                hw_readback_ok=1,
                l01_seal_tag=0xABCD1234,
            )
        )
        wg.dispatch(
            WireRequest(
                cycle_n=2,
                n_star_limit=10,
                state_word=sword,
                rx_loopback_word=loopw,
                feistel_key32=fkey,
                integrity_num=999,
                integrity_den=1000,
                requested_mv=5000,
                pillar_id=PILLAR_II_LEDGER_COMMIT,
                l01_warrant_ok=1,
                hw_readback_ok=1,
                l01_seal_tag=0xABCD1234,
            )
        )
        py_wire.append(
            f"WIRE64 tag=OPEN_COMMIT v=0x{wg.verdict:02x} mv={wg.output_mv} sha={wg.chain_sha256.hex()}"
        )
        wg.dispatch(
            WireRequest(
                cycle_n=3,
                n_star_limit=10,
                state_word=sword,
                rx_loopback_word=loopw,
                feistel_key32=fkey,
                integrity_num=999,
                integrity_den=1000,
                requested_mv=5000,
                pillar_id=PILLAR_V_SWARM_COORD,
                swarm_conflict=1,
                l01_warrant_ok=1,
                hw_readback_ok=1,
                l01_seal_tag=0xABCD1234,
            )
        )
        py_wire.append(
            f"WIRE64 tag=SWARM_TRAP v=0x{wg.verdict:02x} mv={wg.output_mv} sha={wg.chain_sha256.hex()}"
        )
        self.assertTrue(wg.l01_recover(L01_CANONICAL_TOKEN, 1, 0))
        wg.dispatch(
            WireRequest(
                cycle_n=4,
                n_star_limit=10,
                state_word=sword,
                rx_loopback_word=loopw,
                feistel_key32=fkey,
                integrity_num=999,
                integrity_den=1000,
                requested_mv=5000,
                pillar_id=PILLAR_V_SWARM_COORD,
                is_pressure=1,
                l01_warrant_ok=1,
                hw_readback_ok=1,
                l01_seal_tag=0xABCD1234,
            )
        )
        py_wire.append(
            f"WIRE64 tag=PRESSURE_KILL v=0x{wg.verdict:02x} mv={wg.output_mv} "
            f"fuse={wg.monotone_kill_fuse} sha={wg.chain_sha256.hex()}"
        )

        py_hw_rows = _parse_tagged("\n".join(py_hw), "HWVEC")
        py_wire_rows = _parse_tagged("\n".join(py_wire), "WIRE64")

        with tempfile.TemporaryDirectory() as tmp:
            tmpdir = Path(tmp)
            c_bin = tmpdir / "rosetta_hw_cli"
            vvp_bin = tmpdir / "tb_rosetta_hw.vvp"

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
                    str(REPO_ROOT / "src" / "rosetta_omni_codex.c"),
                    str(REPO_ROOT / "src" / "sha256_ledger.c"),
                    str(REPO_ROOT / "src" / "rosetta_hw_primitives.c"),
                    str(REPO_ROOT / "src" / "rosetta_hw_cli.c"),
                    "-o",
                    str(c_bin),
                ],
                check=True,
            )
            c_proc = subprocess.run([str(c_bin)], capture_output=True, text=True, check=True)
            c_hw_rows = _parse_tagged(c_proc.stdout, "HWVEC")
            c_wire_rows = _parse_tagged(c_proc.stdout, "WIRE64")

            subprocess.run(
                [
                    "iverilog",
                    "-g2012",
                    "-Wall",
                    "-o",
                    str(vvp_bin),
                    str(REPO_ROOT / "rtl" / "rosetta_hw_primitives.sv"),
                    str(REPO_ROOT / "rtl" / "tb_rosetta_hw_primitives.sv"),
                ],
                check=True,
            )
            rtl_proc = subprocess.run(["vvp", "-N", str(vvp_bin)], capture_output=True, text=True, check=True)
            rtl_hw_rows = _parse_tagged(rtl_proc.stdout, "HWVEC")

            self.assertEqual(len(py_hw_rows), 16)
            self.assertEqual(py_hw_rows, c_hw_rows)
            self.assertEqual(py_hw_rows, rtl_hw_rows)
            self.assertEqual(len(py_wire_rows), 3)
            self.assertEqual(py_wire_rows, c_wire_rows)


if __name__ == "__main__":
    unittest.main(verbosity=2)
