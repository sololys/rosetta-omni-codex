# Rosetta-OMNI-Codex

[![ORCID](https://img.shields.io/badge/ORCID-0009--0006--0431--6637-A6CE39?style=flat-square)](https://orcid.org/0009-0006-0431-6637)
[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.24032490-4a5568?style=flat-square)](https://doi.org/10.5281/zenodo.24032490)
[![License: All Rights Reserved](https://img.shields.io/badge/License-ALL__RIGHTS__RESERVED-2d3748?style=flat-square)](LICENSE)

> **Constellation Coordinate:** [`(0,0) sololys`](https://github.com/sololys) — [`1 · Word`](https://github.com/sololys/skrivevaerelset) → [`2 · Draft`](https://github.com/sololys/epistemic-architectures-notes) → [`3 · Rule`](https://github.com/sololys/epistemic-architectures) → [`4 · Gate`](https://github.com/sololys/ky-rox-public-demonstrators) → [`5 · Seal`](https://github.com/sololys/monolitt) · **Constitutional Kernel:** `rosetta-omni-codex`

Before current ever reaches a coil, there is an air gap, cold bakelite under the thumb, and a room at `0.00 V DC` where a bad idea costs nothing to throw away. Damage begins only when a system mistakes a fluent sentence for a verified state, or lets a software shortcut jump straight from draft to copper.

**Rosetta-OMNI-Codex** is the zero-dependency constitutional kernel of the `@sololys` architecture. It binds the **Rosetta five-plane isometric membrane**, the **Five Constitutional Anti-Laws**, and the **9-tuple OMNI selection law** into three bit-exact implementations locked at `XOR == 0`:

1. **ISO C11 (`include/`, `src/`):** Compiled under `-std=c11 -Wall -Wextra -Werror -Wconversion -mgeneral-regs-only` with zero FPU instructions in object disassembly and an append-only POSIX `fsync()` SHA-256 witness chain.
2. **Synthesizable SystemVerilog RTL (`rtl/`):** `IEEE 1800-2012` hardware netlist verified under Icarus Verilog (`iverilog -g2012 -Wall`, `vvp -N`) and Yosys synthesis/loop checking (`scc -expect 0`), structurally isolating `rosetta_membrane.sv` with zero voltage or commit output ports.
3. **Pure Python 3.10+ Standard Library (`engines/`):** Exact-integer reference model enforced by AST inspection, paired with the fail-closed [`FASE-SPEIL` PR Candidate Gate](scripts/pr_fase_speil_gate.py).

* **Author:** Marius Egerhei Torjusen · Risør, Norway ([ORCID `0009-0006-0431-6637`](https://orcid.org/0009-0006-0431-6637))
* **Epistemic Boundary (`INSPIRED_BY != IMPLEMENTS != PROVES`):** Bounded `L1` / `L1.5` deterministic software and RTL simulation (`0 mV` / `5000 mV` integer states; software SHA-256 hash chain, not physical WORM media; zero operational authority). Full boundary & IP contract: [`CLAIM_BOUNDARY.md`](CLAIM_BOUNDARY.md) · [`LICENSE`](LICENSE) · [`NOTICE`](NOTICE).

---

## I. Architecture Plate (`Data -> Viten -> Gate -> Energi`)

```text
+-----------------------------------------------------------------------------------+
| 1. ROSETTA MEMBRANE (PhysicalAuthority = 0, CommitAuthority = 0)                  |
|    Planes : Symbol == Control == Silicon == Witness == UI (64-bit XOR == 0)       |
|    Ladder : RAW (0) -> ESTIMATE (1) -> STRUCT (2) -> VIABILITY (3) [0 mV READY]   |
|    Anchor : Rosetta^2 metric pain <= 1000 femto (10^-12), monotonic cycle in N_0  |
+-----------------------------------------+-----------------------------------------+
                                          | unforged 64-bit digest (0 mV)
                                          v
+-----------------------------------------------------------------------------------+
| 2. FIVE CONSTITUTIONAL ANTI-GUARDS                                                |
|    [A1] Anti-Rosetta & Anti-Revariance : Name_L1 == Name_L2 & Obj_L1 != Obj_L2    |
|                                          or D2 entropy disguised as D1 UI         |
|    [A2] Anti-Reversibility             : Dom(Undo) intersect D2 == empty          |
|    [A3] Anti-Engine                    : RAW -> COMMITTED ladder skip -> KILL     |
|    [A4] Anti-E-TOR                     : ENABLE == 1 without L01 seal or margin   |
|    [A5] Anti-Narcissus (Pi_Care)       : 400*(s.m)^2 > 289*||s||^2*||m||^2 -> KILL|
+-----------------------------------------+-----------------------------------------+
                                          |
                                          v
+-----------------------------------------------------------------------------------+
| 3. 9-TUPLE OMNI SELECTION SLUICE: (B, tau_B, O, f, Pi_K, G, xi, C, Omega)         |
|    Care-Field C     : Moreau deadzone absorbs |eps_i| <= C, passes |eps_i| - C    |
|    Fixed-Point Law  : Pi_K(Phi_C(x, u)) == Phi_C(x, u), else u -> PERP            |
|    Trinity Loop     : F(F(s)) == s  AND  y in Omega  AND  cycle_now < cycle_t*    |
|    Inverted Control : Minimize integer ||u||_1 ONLY over surviving candidates     |
|    Observation      : Projection + Verification + Witness Commit + Rosetta^3 HPIS |
|    Subsumption      : KILL (0x00) > TRAP (0x3C) > HOLD (0x5A, 0 mV) > OPEN (0xA5) |
+-----------------------------------------------------------------------------------+
```

---

## II. Build & Deterministic Verification

```bash
# Default target fails closed by design in reversible phase space (HOLD = 0.00 V DC):
make
# -> [HOLD] 0.00 V DC :: Rosetta-OMNI-Codex is at rest in reversible phase space. (exit 1)

# Full verification gate (C11, UBSan/ASan, SV RTL, Yosys, Python, 26-vec XOR==0, Hygiene, Manifest):
make verify
```

Individual verification benches:

```bash
make c11            # ISO C11 unit & POSIX fsync SHA-256 WAL suite (-Werror -mgeneral-regs-only)
make ubsan          # UndefinedBehaviorSanitizer + AddressSanitizer gate
make rtl            # Icarus Verilog IEEE 1800-2012 26-vector testbench (vvp -N)
make yosys          # Yosys RTL synthesis, assertion, & zero combinational loop check (scc -expect 0)
make python         # Python stdlib unit tests, FASE-SPEIL PR gate, & 3-way C11/RTL/Python parity
make hygiene        # Zero leaks, zero FP tokens/AST/FPU opcodes (objdump -d), zero MathJax bugs
make manifest-check # Cryptographic SHA-256 verification against MANIFEST_SHA256.json
```

---

## III. Core Mathematical Hinges

1. **Law of the Cut (*Snittflatens lov*):** `rosetta_membrane` verifies five-plane bit-exact identity and walks candidates from `STAGE_RAW (0)` to `STAGE_VIABILITY (3)`, but holds `ROSETTA_PHYSICAL_AUTHORITY = 0` and `ROSETTA_COMMIT_AUTHORITY = 0`. Asking Rosetta itself to emit `STAGE_COMMITTED (4)` holds at `0 mV` (`HOLD_ROSETTA_NO_COMMIT_AUTHORITY`).
2. **Scale-Invariant 3D Integer $\Pi_{\text{Care}}$ (*Anti-Narcissus*):** Replaces fragile scalar norms with exact 73-bit cross-multiplied cosine geometry over $\mathbf{s}, \mathbf{m} \in \mathbb{Z}^3$:
   $$\Delta_s = 1 - \frac{\mathbf{s}\cdot\mathbf{m}}{\lVert\mathbf{s}\rVert_2 \lVert\mathbf{m}\rVert_2} < \frac{3}{20} \iff \mathbf{s}\cdot\mathbf{m} > 0 \;\land\; 400(\mathbf{s}\cdot\mathbf{m})^2 > 289\lVert\mathbf{s}\rVert_2^2\lVert\mathbf{m}\rVert_2^2$$
   Collinear clones and scaled sycophantic echoes (`1.36x`) latch `KILL`, orthogonal counter-throws pass cleanly, and quiet rest `(0, 0, 0)` holds at `0 mV` without false alarm.
3. **Irreversible `D2` Ledger & Forward Compensation (*Anti-Reversibilitet*):** Once `committed_d2_count > 0`, software `Undo` (`OP_ROLLBACK_OR_UNDO`) latches sticky `VERDICT_KILL (0x00)`. Lawful forward compensation (`OP_FORWARD_COMPENSATE`) preserves witness history and strictly adds positive entropy ($\Delta S_{\text{tot}} = \Delta S_1 + \Delta S_2 > \Delta S_1 > 0$).
4. **Legitimacy Prior to Optimization (*Invertert kontrollteori*):** Candidate controls violating $\Pi_K(\Phi_C(x, u)) = \Phi_C(x, u)$ or $F(F(s)) = s$ are eliminated to $\perp$ before effort comparison — an illegal shortcut with minimal cost $\lVert u \rVert_1 = 2$ never beats a lawful survivor with $\lVert u \rVert_1 = 11$.

---

## IV. Repository Map

| Path | Role |
| :--- | :--- |
| [`include/rosetta_omni_codex.h`](include/rosetta_omni_codex.h) · [`include/rosetta_hw_primitives.h`](include/rosetta_hw_primitives.h) · [`include/doc78_tnd_sluice.h`](include/doc78_tnd_sluice.h) · [`include/iks_rfm_etor_ifm_sluice.h`](include/iks_rfm_etor_ifm_sluice.h) | ISO C11 types, fault bitmasks, `v1.1` hardware sluice interfaces, `v1.2` Document 78 sluice, and `v1.3` elementary `IKS -> RFM -> Rosetta -> E-TOR -> IFM` sluice. |
| [`include/sha256_ledger.h`](include/sha256_ledger.h) · [`src/sha256_ledger.c`](src/sha256_ledger.c) | Zero-dependency FIPS 180-4 SHA-256 and POSIX `fsync()` witness hash chain. |
| [`src/rosetta_omni_codex.c`](src/rosetta_omni_codex.c) · [`src/rosetta_hw_primitives.c`](src/rosetta_hw_primitives.c) · [`src/doc78_tnd_sluice.c`](src/doc78_tnd_sluice.c) · [`src/iks_rfm_etor_ifm_sluice.c`](src/iks_rfm_etor_ifm_sluice.c) | Zero-FPU C11 state machines, Moreau split, Feistel64, `WHT8`/`NTT8_65537`, `64B` wire gate, Document 78 sluice, and `v1.3` two-beat `RFM` + monotonic `IFM` `OR`-fuse. |
| [`rtl/rosetta_membrane.sv`](rtl/rosetta_membrane.sv) · [`rtl/rosetta_hw_primitives.sv`](rtl/rosetta_hw_primitives.sv) · [`rtl/doc78_tnd_sluice.sv`](rtl/doc78_tnd_sluice.sv) · [`rtl/iks_rfm_etor_ifm_sluice.sv`](rtl/iks_rfm_etor_ifm_sluice.sv) | Synthesizable Rosetta membrane, `v1.1` hardware primitives, `v1.2` Document 78 sluice, and `v1.3` elementary `IKS -> RFM -> E-TOR -> IFM` sluice (`synth_ice40`). |
| [`rtl/rosetta_omni_codex_top.sv`](rtl/rosetta_omni_codex_top.sv) · [`rtl/tb_rosetta_omni_codex.sv`](rtl/tb_rosetta_omni_codex.sv) · [`rtl/tb_doc78_sluice.sv`](rtl/tb_doc78_sluice.sv) | Top-level OMNI sluice, 26-vector codex testbench, and 24-step cyclic voltammetry & fault testbench. |
| [`engines/rosetta_omni_codex.py`](engines/rosetta_omni_codex.py) · [`engines/rosetta_hw_primitives.py`](engines/rosetta_hw_primitives.py) · [`engines/doc78_tnd_sluice.py`](engines/doc78_tnd_sluice.py) · [`engines/iks_rfm_etor_ifm_sluice.py`](engines/iks_rfm_etor_ifm_sluice.py) | Pure Python 3.10+ stdlib reference kernels and `SoftwareWitnessWAL`. |
| [`docs/ROSETTA_OMNI_CODEX_SPEC_v1_0.md`](docs/ROSETTA_OMNI_CODEX_SPEC_v1_0.md) | Complete mathematical specification of Rosetta, the 5 Anti-Laws, 9-tuple OMNI, `v1.1` primitives, `v1.2` Document 78 sluice, and `v1.3` elementary sluice. |
| [`tests/test_c11_rtl_python_parity.py`](tests/test_c11_rtl_python_parity.py) · [`tests/test_hw_primitives_parity.py`](tests/test_hw_primitives_parity.py) · [`tests/test_doc78_sluice_parity.py`](tests/test_doc78_sluice_parity.py) · [`tests/test_irei_sluice_parity.py`](tests/test_irei_sluice_parity.py) | Three-way `XOR == 0` parity suites across C11, SystemVerilog RTL, and Python. |
| [`scripts/pr_fase_speil_gate.py`](scripts/pr_fase_speil_gate.py) | Fail-closed `FASE-SPEIL` pull-request candidate triage gate (`KILL > TRAP > HOLD > OPEN`). |
| [`CLAIM_BOUNDARY.md`](CLAIM_BOUNDARY.md) · [`MANIFEST_SHA256.json`](MANIFEST_SHA256.json) | Epistemic boundary contract and cryptographic SHA-256 tree seal. |

---

## V. Sibling Rooms in the `@sololys` Constellation

* **[`epistemic-architectures`](https://github.com/sololys/epistemic-architectures) (`3 · Rule`):** Canonical specifications, `KY v1.5` grammar, and governance contracts.
* **[`ky-rox-public-demonstrators`](https://github.com/sololys/ky-rox-public-demonstrators) (`4 · Gate`):** Domain microtests and `iCE40UP5K-SG48` post-PnR hardware demonstrators.
* **[`KOSMOS`](https://github.com/sololys/KOSMOS):** Symplectic 3D phase-space and structural realization gates.
* **[`omega-gate-qnx`](https://github.com/sololys/omega-gate-qnx):** QNX Neutrino 8.0 microkernel resource-manager consequence gate (`/dev/omega_gate`).
* **[`carbon-bench`](https://github.com/sololys/carbon-bench):** Zero-float multi-substrate fracture-test workbench (`C11 + Rust + RTL + iCE40UP5K STA`).
* **[`monolitt`](https://github.com/sololys/monolitt) (`5 · Seal`):** Cryptographic witness registry sealing constellation `HEAD` commits and Merkle roots.

---

<p align="center"><code>CANDIDATE != AUTHORIZATION != WITNESSED CONSEQUENCE · 0.00 V DC</code></p>
