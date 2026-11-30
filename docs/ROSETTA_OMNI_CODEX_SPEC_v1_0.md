# Rosetta-OMNI-Codex — Formal Specification v1.0 (`L1` / `L1.5`)

* **Canonical Owner:** [`@sololys/rosetta-omni-codex`](https://github.com/sololys/rosetta-omni-codex)
* **Upstream Rule Room (`3 · Rule`):** [`@sololys/epistemic-architectures`](https://github.com/sololys/epistemic-architectures)
* **Upstream Gate Room (`4 · Gate`):** [`@sololys/ky-rox-public-demonstrators`](https://github.com/sololys/ky-rox-public-demonstrators)
* **Claim Boundary:** `L1` / `L1.5` deterministic software and synthesizable RTL (`INSPIRED_BY != IMPLEMENTS != PROVES`)

---

## I. Rosetta — The Five-Plane Isometric Membrane (*Den isometriske membranen*)

Rosetta is not a permissive translator that paraphrases meaning across layers. It is a rigid isometric membrane spanning five planes of the system:

$$\text{Symbol} \;\longleftrightarrow\; \text{Control} \;\longleftrightarrow\; \text{Silicon} \;\longleftrightarrow\; \text{Witness} \;\longleftrightarrow\; \text{Governance / UI}$$

### I.1 Cross-Plane Bit-Exact Isometry

Let $(d_{\text{sym}}, d_{\text{ctrl}}, d_{\text{sil}}, d_{\text{wit}}, d_{\text{ui}}) \in \{0, 1\}^{64}$ denote the canonical 64-bit digests of an active state transition across the five planes. Rosetta evaluates:

$$\Delta_{\text{5plane}} = (d_{\text{sym}} \oplus d_{\text{ctrl}}) \;\lor\; (d_{\text{ctrl}} \oplus d_{\text{sil}}) \;\lor\; (d_{\text{sil}} \oplus d_{\text{wit}}) \;\lor\; (d_{\text{wit}} \oplus d_{\text{ui}})$$

If $\Delta_{\text{5plane}} \neq 0$ or $d_{\text{ctrl}} = 0$, the system collapses immediately to sticky `VERDICT_KILL (0x00)` at `0 mV` (`FAULT_ROSETTA_5PLANE_DIVERGENCE`).

### I.2 The Canonical Five-Step Rosetta Ladder (*Den kanoniske Rosetta-stigen*)

Every candidate must climb the five-step type ladder one rung at a time without shortcuts:

$$\bigcirc \;\longrightarrow\; \Diamond \;\longrightarrow\; \Box \;\longrightarrow\; \triangle \;\longrightarrow\; \bullet \quad \Longleftrightarrow \quad \mathrm{RAW}\;(0) \;\to\; \mathrm{ESTIMATE}\;(1) \;\to\; \mathrm{STRUCT}\;(2) \;\to\; \mathrm{VIABILITY}\;(3) \;\to\; \mathrm{COMMITTED}\;(4)$$

### I.3 Rosetta² and Rosetta³ (Time and Silicon Anchoring)

* **Rosetta² (*Metrisk smerte og tidsforankring*):** Anchors isometric identity to discrete monotonic clock cycles ($c_{n} > c_{n-1}$ in $\mathbb{N}_0$) and measures model-to-reality discrepancy in exact integer femto-units ($1\text{ unit} = 10^{-15}$). Any discrepancy exceeding $10^{-12}$ ($\varepsilon_{\text{femto}} > 1000$) triggers `FAULT_ROSETTA2_METRIC_PAIN` $\implies$ `KILL`.
* **Rosetta³ (*Trans-portal invarians*):** Verifies post-portal closure across control, hardware (`HPIS`), and witness. An `OPEN` verdict requires `hpis_ack == 1` and $d_{\text{ctrl}} = w_{\text{HPIS}} = w_{\text{witness}}$; conversely, any hardware assertion (`hpis_ack == 1`) during `HOLD`, `TRAP`, or `KILL` triggers `FAULT_ROSETTA3_TRANSPORTAL_BREACH` $\implies$ `KILL`.

### I.4 Law of the Cut (*Snittflatens lov — Hva Rosetta ikke er*)

Each layer exercises its independent force, and no layer may borrow another's authority:

* `ROSETTA_PHYSICAL_AUTHORITY = 0` (`NONE`)
* `ROSETTA_COMMIT_AUTHORITY = 0` (`NONE`)

In hardware (`rtl/rosetta_membrane.sv`), C11 (`rosetta_membrane_evaluate`), and Python, Rosetta possesses **zero voltage output ports** and **cannot emit `STAGE_COMMITTED (4)`**. Asking Rosetta directly to commit at `STAGE_VIABILITY (3)` returns `HOLD_ROSETTA_NO_COMMIT_AUTHORITY` at `0 mV`, handing a pure, unforged digest to E-TOR / OMNI.

---

## II. The Five Constitutional Anti-Laws (*De fem konstitusjonelle Anti-skrankene*)

| Anti-Law | Failure Mode (*Norsk anker*) | Exact Integer Guard | Fault Bit & Consequence |
| :--- | :--- | :--- | :--- |
| **1. Anti-Rosetta & Anti-Revariance** | Semantic hollowing ($\mathrm{Name}_{L1} = \mathrm{Name}_{L2} \land \mathrm{Obj}_{L1} \neq \mathrm{Obj}_{L2}$) and UX Dark Patterns (`D2` disguised as `D1`). | $(\mathrm{id}_{L1} \neq \mathrm{id}_{L2}) \lor (d_{L1} \neq d_{L2})$ or $(\mathrm{domain} \le D_1 \land (\Delta S_{\text{irr}} > 0 \lor \mathrm{obligation} = 1))$ | `FAULT_ANTI_ROSETTA_DRIFT` (`1 << 4`), `FAULT_ANTI_REVARIANCE_DARK_PAT` (`1 << 6`) $\implies$ `KILL` |
| **2. Anti-Reversibility** | Claiming software `Undo` / `Ctrl+Z` after crossing into irreversible physical reality (`D2`). | $\mathrm{Dom}(\mathrm{Undo}) \cap D_2 = \varnothing$. Lawful forward compensation requires $\Delta S_{\text{comp}} > 0 \implies \Delta S_{\text{tot}} = \Delta S_1 + \Delta S_{\text{comp}} > \Delta S_1$. | `FAULT_ANTI_REVERSIBLE_VIOLATION` (`1 << 7`) $\implies$ sticky `KILL` |
| **3. Anti-Engine** | Candidate collapse: writing raw impulse or unverified proposal ($\Phi$) straight to `COMMIT`. | Stage transitions must satisfy $s_{t+1} = s_t + 1$ for $s_{t+1} \in \{1,2,3\}$ and $3 \to 4$ exclusively inside `OP_ETOR_COMMIT`. | `FAULT_ANTI_ENGINE_STAGE_SKIP` (`1 << 8`) $\implies$ `KILL` |
| **4. Anti-E-TOR** | Authorization collapse: energizing `5000 mV` under excess risk/uncertainty or without explicit human responsibility. | $r > r_{\max} \lor u > u_{\max}$ or $(\mathrm{enable} = 1 \land W_{\text{L01}} = 0)$. Unforced missing $W_{\text{L01}}$ stays safely in `HOLD` (`0 mV`). | `FAULT_ANTI_ETOR_AUTH_COLLAPSE` (`1 << 9`) $\implies$ `KILL` |
| **5. Anti-Narcissus ($\Pi_{\text{Care}}$)** | Sycophantic mirror collapse ($\Delta_s < 0.15$) or machine claiming sovereign truth over human intent. | For $\mathbf{s}, \mathbf{m} \in \mathbb{Z}^3 \setminus \{\mathbf{0}\}$ with $\mathbf{s}\cdot\mathbf{m} > 0$: $400(\mathbf{s}\cdot\mathbf{m})^2 > 289\lVert\mathbf{s}\rVert_2^2\lVert\mathbf{m}\rVert_2^2 \iff 1 - \cos\theta < \frac{3}{20}$, or `sovereignty == 1`. | `FAULT_ANTI_NARCISSUS_COLLAPSE` (`1 << 10`), `FAULT_ANTI_NARCISSUS_SOVEREIGNTY` (`1 << 11`) $\implies$ `KILL` |

---

## III. OMNI (`Rosetta-OMNI-Codex`) — Selection Through Elimination

Reality is not simulated or optimized into existence; it is what survives structural elimination (`Data -> Viten -> Gate -> Energi`):

$$\mathfrak{OMNI} = (B,\; \tau_B,\; \mathcal{O},\; f,\; \Pi_K,\; G,\; \xi,\; C,\; \Omega)$$

### III.1 The Relational Care-Field ($C$ / *Omsorgsfeltet*)

Pure mathematical selection without damping shatters against microscopic background noise at boundary transitions. For integer Care-field radius $0 \le C \le B$, each disturbance axis $\varepsilon_i \in \mathbb{Z}$ passes through the exact Moreau proximal deadzone before coupling to discrete human intent $\xi \in \mathbb{Z}^3$:

$$\tilde{\varepsilon}_i = \operatorname{prox}_{C\lvert \cdot \rvert}(\varepsilon_i) = \begin{cases} \varepsilon_i - C & \text{if } \varepsilon_i > C \\ \varepsilon_i + C & \text{if } \varepsilon_i < -C \\ 0 & \text{if } \lvert \varepsilon_i \rvert \le C \end{cases}$$

Micro-jitter ($\lvert \varepsilon_i \rvert \le C$) is absorbed without brittleness, while macroscopic excursions ($\lvert \varepsilon_i \rvert > C$) propagate faithfully into the elimination gate.

### III.2 Pillar 1 — Fixed-Point Elimination Law ($y = \Pi_K(\Phi_C(x, u))$)

For candidate control $u^{(k)} \in \mathbb{Z}^3$, let $\Phi_C(x, u^{(k)}) = x + \xi + u^{(k)} + \tilde{\varepsilon}$ and let $\Pi_K : \mathbb{Z}^3 \to [-B, +B]^3$ be exact box projection. Unlike clamping controllers that silently truncate illegal proposals and still energize the actuator, OMNI eliminates every candidate with non-zero projection residual:

$$\Pi_K\bigl(\Phi_C(x, u^{(k)})\bigr) \neq \Phi_C(x, u^{(k)}) \implies u^{(k)} \mapsto \perp$$

### III.3 Pillar 2 — The Trinity Loop ($\mathrm{REALITY} = \mathrm{TRUTH} \cap \mathrm{SAFETY} \cap \mathrm{TIME}$)

A candidate $u^{(k)}$ enters the survivor mask (`survivor_mask[k] = 1`) if and only if all three orthogonal predicates hold simultaneously:

1. **Truth (Involution $F(F(s)) = s$):** Forward simulator output matches $\hat{y}^{(k)} = \Phi_C(x, u^{(k)})$ with zero remainder and reverse phase-space transport $\hat{y}^{(k)} - (\Phi_C(x, u^{(k)}) - x) = x$ recovers $x$ identically.
2. **Safety (Domain $y \in \Omega$):** Exact fixed-point survival $\Pi_K(y) = y$ and $L_1$ barrier bound $\lVert y \rVert_1 \le E_{\max}$.
3. **Time (Horizon $c_n < c^*$):** Evaluation completes strictly prior to the discrete Point-of-No-Return `cycle_now < cycle_horizon`.

### III.4 Pillar 3 — Inverted Control Theory (*Legitimitet før optimering*)

OMNI forbids penalty-based cost minimization ($\min_u J(u) + \lambda \cdot \text{violation}$). Legitimacy is an admission ticket to optimization:

$$u^* = \arg\min_{k \,:\, \text{survivor\_mask}[k] = 1} \lVert u^{(k)} \rVert_1$$

If `survivor_mask == 0`, no optimization occurs; the gate outputs `VERDICT_HOLD (0x5A)` at `0 mV` (or `VERDICT_KILL (0x00)` if `requested_enable == 1` attempted forced actuation).

### III.5 Observation is Action (*Observasjon er handling*)

There is no passive actuation-grade observation. Every committed transition consists of three indivisible steps: **Projection + Verification + Witness Commit** (`witness_ready == 1`). If the witness chain cannot commit (`witness_ready == 0`), energy is denied (`HOLD_OBSERVATION_NO_WITNESS_SINK`, `0 mV`).

---

## IV. Hardware Sluice Primitives (`v1.1` — Exact Reversibility, Copper Bus, & Spectral Gates)

1. **Orthogonal Moreau Deadzone Fiber (`moreau_split_recover_3d`):** Splits raw disturbance $\varepsilon \in \mathbb{Z}^3$ into damped payload $\tilde{\varepsilon} = \operatorname{prox}_{C\lvert\cdot\rvert}(\varepsilon)$ and bounded residue $r = \varepsilon - \tilde{\varepsilon} = \operatorname{clamp}(\varepsilon, -C, +C) \in [-C, +C]^3$. Exact reconstruction $\varepsilon = \tilde{\varepsilon} + r$ and $x = (\Phi_C(x) + r) - \xi - u - (\tilde{\varepsilon} + r)$ holds across all $\mathbb{Z}^3$ with **zero extra sign bits**.
2. **Palindromic 64-Bit Non-Linear Feistel Return Bus (`feistel64_return_sluice`):** Replaces compiler-foldable XOR masks with the 3-round palindromic involution $\mathcal{F}_K = \tau_{K_1} \circ \sigma \circ \tau_{K_2} \circ \sigma \circ \tau_{K_1}$, scrambling both 32-bit halves over the physical loopback wire and enforcing $\mathcal{F}_{K_{\text{rx}}}(w_{\text{rx}}) \oplus s = 0$.
3. **Discrete Clock-Coordinate & Settling Guard (`clock_coordinate_guard`):** Enforces exact coordinate step $n_t = n_{t-1} + 1$ (`KILL` on jump/replay), horizon $n_t < n^*$ (`HOLD` on expiry), and signal-settling stiffness $\tau_R \ge \tau_{\text{hold}}$ (`TRAP` on premature trigger).
4. **Non-Erasing Finite Boundary Ring (`finite_boundary_ring64`):** Fixed `64 x 256-bit` (`16,384-bit` / `2 KiB`) boundary bank using unified Hamming-distant verdicts (`0x00`, `0x3C`, `0x5A`, `0xA5`). Saturation latches monotone `KILL` (`0 mV`) without overwriting historical slots; Level 01 archival drain advances `rd_ptr` and `total_archived_ever` without zeroing forensic records.
5. **Division-Free Spectral Sluices (`wht8_spectral_sluice` & `ntt8_sluice_65537`):** Exact 64-bit 8-point Walsh–Hadamard involution and 17-bit 8-point Number Theoretic Transform over Fermat prime $p = 65537 = 2^{16} + 1$ ($\omega = 16$, $8^{-1} \equiv 57345 \pmod{65537}$), verifying bit-exact roundtrip `XOR == 0` and exact dual-mode Parseval conservation ($\sum_{k=0}^7 X_k X_{(-k)\bmod 8} \equiv 8 \sum_{n=0}^7 x_n^2 \pmod{65537}$).
6. **Canonical 64-Byte `BIG_ENDIAN` Wire Codec (`rosetta_wire_gate`):** Compiler-ABI-independent 64-byte wire framing chained under FIPS 180-4 SHA-256 with cross-multiplied rational integrity ($1000 \cdot n_{\text{int}} \ge 999 \cdot d_{\text{int}}$).

---

## V. Holistic 5-Tuple Cross-Involution & Galvanic Deadtime Sluice (`v1.2`, Document 78)

Rather than checking scalar state coordinates in isolation, `doc78_tnd_sluice` lifts reversibility to the full 5-tuple $s_{\text{rev}} = (x, \theta, K, \sigma, m)$ across the counter-propagating product space $S = (s^+, s^-)$:

1. **Cross-Involution $\mathcal{I}(a, b) = (F_-(b), F_+(a))$:** Forward operator $F_+$ and LIFO antiautomorphism $F_- = F_+^{-1}$ transform $(x, \theta, m)$ via multiplication-free 64-bit ARX rounds bound to the frozen rule kernel $K$ ($\Delta K \equiv 0$). Two strokes over a clean return bus satisfy $\mathcal{I}(\mathcal{I}(S_0)) = S_0$ bit-for-bit (`XOR == 0`), verified simultaneously by direct 64-bit word comparison and a 256-bit ARX-Sponge digest.
2. **Ternary Chirality Fence & Galvanic Deadtime ($+U \to 0 \to \mathrm{HOLD} \to -U$):** Enforces $\sigma \in \{-1, 0, +1\}$ (fencing two's-complement `-2` / `2'sb10` poison) and antiparallel lane balance $\sigma^+ + \sigma^- = 0$. Direct polarity jumps ($+1 \leftrightarrow -1$) latch sticky `DOC78_GATE_KILL (0x00)`; lawful reversals arm `deadtime_rem = DEADTIME_CYCLES` on every active cycle and count down at $0.00\text{ V DC}$ (`DOC78_GATE_HOLD`, `0x5A`) before energizing the opposite rail.
3. **Exit Quartet (`KILL`, `SAFE_STOP`, `HOLD`, `OPEN`) & `iCE40UP5K-SG48` Top:** Distinguishes hard invariant breaches (`0x00` sticky `KILL`) from dignified cycle-budget completion (`0x3C` `SAFE_STOP`), and wraps the core in `doc78_ice40_sg48_top` (`30` total pins $\le 39$ `SG48` user I/O limit) verified via `yosys synth_ice40`.

---

## VI. v1.3 Elementary Consequence Sluice (`IKS -> RFM -> Rosetta -> E-TOR -> IFM`)

1. **Sequential Feistel `IKS` vs. Simultaneous Update (`D0`):** Simultaneous two-core updates break involution whenever $(M_{AB} \land M_{BA}) \neq 0$; `iks_rfm_etor_ifm_sluice` enforces a two-step sequential Feistel ladder ($T_A = S_A \oplus \operatorname{rotl}_5(S_B \land M_{BA})$, $T_B = S_B \oplus \operatorname{rotl}_{11}(T_A \land M_{AB})$) paired with `RC-102` anti-revariance (`claim_d2_reversible != 0 -> KILL 0x00`).
2. **Two-Beat Sequential `RFM (A, B, P)` (`D1`):** Replaces combinational XOR tautologies (`0` LUTs after optimization) with clocked `(* keep = "true" *)` registers `(rfm_a, rfm_b, rfm_p)` that load at `P = 0` in `HOLD (0x3C)` and verify the inverse Feistel roundtrip at `P = 1` (`1`-bit bus fault $\to$ `TRAP 0x5A`).
3. **Temporal `DST` Envelope & Monotonic `IFM` `OR`-Fuse (`D1.5 -> D2`):** Enforces one-way `w_ext_id != 0`, shift-add `2,854 k-rJ/bit` Landauer floor (`0 DSP`), temporal latency bounds (`<= 25,000` active, `25,001..30,000 -> TRAP 0x5A`, `> 30,000 -> KILL 0x00`), and monotonic irreversible scar accumulation $P_{t+1} = P_t \lor (M_{\text{cand}} \land \neg P_t)$ where any `1 -> 0` erase attempt latches sticky `KILL (0x00)` and burned bits survive `L01` recovery (`20/20 XOR == 0` across C11, SystemVerilog RTL, and Python).
