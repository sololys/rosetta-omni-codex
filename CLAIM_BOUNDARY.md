# Claim & Authority Boundary (`INSPIRED_BY != IMPLEMENTS != PROVES`)

This repository (`rosetta-omni-codex`) is a bounded **`L1` / `L1.5` deterministic software and synthesizable RTL reference kernel**. Treat the evidence class of every artifact as part of the data:

| Artifact Class | Demonstrated (`L1` / `L1.5`) | Explicitly Not Claimed |
| :--- | :--- | :--- |
| **ISO C11 Kernel (`src/`)** | Deterministic exact-integer execution (`-std=c11 -Werror -mgeneral-regs-only`), UBSan/ASan clean, zero FPU instructions in disassembly (`objdump -d`). | Certified safety-PLC firmware, SIL-4/DO-178C certification, or physical relay actuation. |
| **SystemVerilog RTL (`rtl/`)** | Synthesizable `IEEE 1800-2012` gate netlist (`iverilog -g2012 -Wall`, `vvp -N`, `yosys` `hierarchy -check`, `check -assert`, `scc -expect 0`) in `XOR == 0` lockstep with C11 and Python across 26 vectors. | Post-silicon tapeout, measured copper rail voltage (`0.00 V DC` / `5.00 V DC` are integer millivolt states `0` / `5000`), or physical galvanic isolation without external Level 01 hardware. |
| **Software Witness Ledger (`sha256_ledger.c`, `SoftwareWitnessWAL`)** | Append-only FIPS 180-4 SHA-256 hash chain flushed to POSIX storage via `fsync()`, with deterministic sequence and tamper detection. | Physical Write-Once-Read-Many (WORM) optical/fuse media or external hardware security module (HSM) anchoring. |
| **Rosetta Membrane (`rosetta_membrane`)** | Bit-exact 5-plane digest verification and 5-step type-ladder progression up to `STAGE_VIABILITY (3)`. | Physical or commit authority (`ROSETTA_PHYSICAL_AUTHORITY == 0`, `ROSETTA_COMMIT_AUTHORITY == 0`). |
| **PR Candidate Gate (`scripts/pr_fase_speil_gate.py`)** | Deterministic `KILL > TRAP > HOLD > OPEN` pull-request triage helper under `permissions: contents: read`. | Autonomous merge authority or cryptographic identity PKI. |

## Non-Negotiable Separation

1. **`INSPIRED_BY != IMPLEMENTS != PROVES`:** Passing `make verify` proves deterministic `L1` software and RTL testbench consistency over the checked repository tree only.
2. **One-Way Actuation Boundary:** `rail_mv == 5000` implies candidate survival inside $K$, explicit Level 01 responsibility attestation, indivisible witness readiness, and Rosetta³ feedback closure ($u \neq 0 \implies x \in K \land W_{\text{ext}} \neq \varnothing$). The converse never holds: a lawful state in `HOLD` rests at `0 mV`.
3. **Level 01 Sovereignty:** Register `KILL` is sticky across software cycles and clears only via an explicit Level 01 reset record (`OP_L01_RESET`) that appends to witness history without erasing committed `D2` counts or accumulated entropy.
