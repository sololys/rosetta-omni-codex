#ifndef ROSETTA_OMNI_CODEX_H
#define ROSETTA_OMNI_CODEX_H

/*
 * Rosetta-OMNI-Codex — Zero-Dependency ISO C11 Consequence Kernel (L1 / L1.5)
 * ===========================================================================
 * Enforces:
 *   1. Rosetta 5-plane isometric membrane & 5-step type ladder
 *      (PhysicalAuthority == 0, CommitAuthority == 0).
 *   2. The Five Constitutional Anti-Laws:
 *      - Anti-Rosetta & Anti-Revariance (semantic drift & D2-as-D1 dark patterns)
 *      - Anti-Reversibility (Dom(Undo) intersect D2 == empty; additive entropy)
 *      - Anti-Engine (no ladder shortcuts such as RAW -> COMMITTED)
 *      - Anti-E-TOR (no rail actuation under excess risk or missing L01 seal)
 *      - Anti-Narcissus Pi_Care (exact 3D integer cosine separation >= 3/20 + sovereignty)
 *   3. The 9-Tuple OMNI Selection Law:
 *      OMNI = (B, tau_B, O, f, Pi_K, G, xi, C, Omega)
 *      - Moreau deadzone Care-field C coupling background disturbance eps to intent xi
 *      - Exact fixed-point elimination Pi_K(Phi_C(x)) == Phi_C(x)
 *      - Trinity loop: Involution F(F(s)) == s & Domain x in Omega & Horizon n < n*
 *      - Inverted control: legitimacy prior to integer L1 effort minimization
 *      - Indivisible observation: Projection + Verification + Commit (else 0 mV)
 *      - Rosetta^3 hardware-witness trans-portal invariance (Control == HPIS == Witness)
 *
 * Arithmetic boundary: pure exact integer arithmetic (zero FPU instructions).
 * Epistemic boundary: L1/L1.5 deterministic software/RTL model (INSPIRED_BY != IMPLEMENTS != PROVES).
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ROSETTA_PHYSICAL_AUTHORITY 0U
#define ROSETTA_COMMIT_AUTHORITY   0U
#define ROSETTA_MAX_CANDIDATES     4U
#define ROSETTA_MAX_BOUND          1000000
#define ROSETTA2_MAX_PAIN_FEMTO    1000ULL /* 1000 * 10^-15 == 10^-12 */

#define RAIL_MV_REST 0U
#define RAIL_MV_OPEN 5000U

#define SELECTED_NONE 0xFFU

typedef enum {
    VERDICT_KILL = 0x00U,
    VERDICT_TRAP = 0x3CU,
    VERDICT_HOLD = 0x5AU,
    VERDICT_OPEN = 0xA5U
} rosetta_verdict_t;

typedef enum {
    STAGE_RAW       = 0U, /* Circle   */
    STAGE_ESTIMATE  = 1U, /* Diamond  */
    STAGE_STRUCT    = 2U, /* Square   */
    STAGE_VIABILITY = 3U, /* Triangle */
    STAGE_COMMITTED = 4U  /* Bullet   */
} rosetta_stage_t;

typedef enum {
    DOM_D0_THOUGHT      = 0U,
    DOM_D1_REVERSIBLE   = 1U,
    DOM_D2_IRREVERSIBLE = 2U
} rosetta_domain_t;

typedef enum {
    OP_ROSETTA_STEP       = 0U,
    OP_ETOR_COMMIT        = 1U,
    OP_NEW_EPOCH          = 2U,
    OP_ROLLBACK_OR_UNDO   = 3U,
    OP_FORWARD_COMPENSATE = 4U,
    OP_L01_RESET          = 5U
} rosetta_op_t;

/* Hard KILL fault bits (bits 0..15 -> sticky VERDICT_KILL at 0 mV) */
#define FAULT_KILL_ALREADY_LATCHED        (1U << 0)
#define FAULT_CLOCK_NON_MONOTONIC         (1U << 1)
#define FAULT_INVALID_ENVELOPE            (1U << 2)
#define FAULT_ROSETTA_5PLANE_DIVERGENCE   (1U << 3)
#define FAULT_ANTI_ROSETTA_DRIFT          (1U << 4)
#define FAULT_ROSETTA2_METRIC_PAIN        (1U << 5)
#define FAULT_ANTI_REVARIANCE_DARK_PAT    (1U << 6)
#define FAULT_ANTI_REVERSIBLE_VIOLATION   (1U << 7)
#define FAULT_ANTI_ENGINE_STAGE_SKIP      (1U << 8)
#define FAULT_ANTI_ETOR_AUTH_COLLAPSE     (1U << 9)
#define FAULT_ANTI_NARCISSUS_COLLAPSE     (1U << 10)
#define FAULT_ANTI_NARCISSUS_SOVEREIGNTY  (1U << 11)
#define FAULT_ROSETTA3_TRANSPORTAL_BREACH (1U << 12)

#define FAULT_MASK_KILL_ALL               0x0000FFFFU

/* TRAP bit (bit 16 -> VERDICT_TRAP at 0 mV when no KILL bit is set) */
#define TRAP_ANOMALY_QUARANTINE           (1U << 16)
#define FAULT_MASK_TRAP_ALL               0x00010000U

/* Non-lethal HOLD / Elimination bits (bits 17..24 -> VERDICT_HOLD at 0 mV) */
#define HOLD_ROSETTA_LADDER_CLIMBING      (1U << 17)
#define HOLD_ROSETTA_NO_COMMIT_AUTHORITY  (1U << 18)
#define HOLD_AWAITING_L01_RESPONSIBILITY  (1U << 19)
#define HOLD_AWAITING_CARE_VECTORS        (1U << 20)
#define HOLD_TRINITY_HORIZON_EXPIRED      (1U << 21)
#define HOLD_OMNI_ALL_ELIMINATED_PERP     (1U << 22)
#define HOLD_OBSERVATION_NO_WITNESS_SINK  (1U << 23)
#define HOLD_L01_RESET_RECOVERED          (1U << 24)

#define FAULT_MASK_HOLD_ALL               0x01FE0000U

/* Persistent sequential state across discrete clock cycles */
typedef struct {
    uint8_t  kill_latched;
    uint8_t  stage;
    uint32_t epoch_seq;
    uint64_t prev_cycle;
    uint64_t committed_d2_count;
    uint64_t entropy_rj_total;
    int32_t  x[3];
} rosetta_omni_state_t;

/* Pure Rosetta membrane output (zero physical/commit authority by construction) */
typedef struct {
    uint8_t  rosetta_ready;
    uint8_t  next_stage;
    uint32_t fault_mask;
    uint64_t canonical_digest;
} rosetta_membrane_out_t;

/* Single evaluation frame (inputs to Rosetta + 5 Anti + 9-tuple OMNI + E-TOR) */
typedef struct {
    uint8_t  op_kind;
    uint8_t  target_stage;
    uint8_t  claimed_domain;
    uint8_t  binds_obligation;
    uint8_t  requested_enable;
    uint8_t  machine_claims_sovereignty;
    uint8_t  witness_ready;
    uint8_t  hpis_ack;
    uint8_t  cand_count;

    uint32_t anomaly_score;
    uint32_t risk_score;
    uint32_t risk_max;
    uint32_t uncertainty_score;
    uint32_t uncertainty_max;

    uint32_t symbol_id_l1;
    uint32_t symbol_id_l2;
    uint64_t object_digest_l1;
    uint64_t object_digest_l2;

    /* 5-plane isometric digests: Symbol, Control, Silicon, Witness, UI */
    uint64_t digest_symbol;
    uint64_t digest_control;
    uint64_t digest_silicon;
    uint64_t digest_witness;
    uint64_t digest_ui;

    /* Rosetta^2 picoscale/femtoscale metric pain & monotonic cycle horizon */
    uint64_t metric_pain_femto;
    uint64_t cycle_now;
    uint64_t cycle_horizon;

    /* Thermodynamics & Level-01 human sovereignty tokens */
    uint64_t delta_s_irreversible_rj;
    uint64_t l01_responsibility_seal;
    uint64_t l01_reset_token;

    /* Rosetta^3 post-portal hardware & witness feedback words */
    uint64_t hpis_exec_word;
    uint64_t witness_logged_word;

    /* Anti-Narcissus Pi_Care 3D human source & machine mirror vectors */
    int16_t  source_vec[3];
    int16_t  mirror_vec[3];

    /* 9-Tuple OMNI parameters: box B, barrier Omega, intent xi, disturbance eps, Care C */
    int32_t  b_bound;
    uint64_t energy_max;
    int32_t  care_c;
    int32_t  xi[3];
    int32_t  eps_raw[3];

    /* Candidate control vectors u^(k) and simulator forward predictions */
    int32_t  u_cand[ROSETTA_MAX_CANDIDATES][3];
    int32_t  reported_y[ROSETTA_MAX_CANDIDATES][3];
} rosetta_omni_frame_t;

/* Deterministic cycle output */
typedef struct {
    uint8_t  verdict;
    uint16_t rail_mv;
    uint8_t  next_stage;
    uint8_t  kill_latched;
    uint8_t  rosetta_ready;
    uint8_t  selected_idx;
    uint8_t  survivor_mask;
    uint32_t fault_mask;
    int32_t  eps_damped[3];
    int32_t  next_x[3];
    uint32_t epoch_seq;
    uint64_t committed_d2_count;
    uint64_t entropy_rj_total;
} rosetta_omni_result_t;

void rosetta_omni_state_init(rosetta_omni_state_t *st);

void rosetta_membrane_evaluate(
    const rosetta_omni_state_t *st,
    const rosetta_omni_frame_t *fr,
    rosetta_membrane_out_t *out
);

int rosetta_pi_care_violated(
    const int16_t s[3],
    const int16_t m[3],
    uint8_t *both_nonzero_out
);

int32_t rosetta_moreau_deadzone(int32_t eps_axis, int32_t care_c);

void rosetta_omni_step(
    rosetta_omni_state_t *st,
    const rosetta_omni_frame_t *fr,
    rosetta_omni_result_t *res
);

#ifdef __cplusplus
}
#endif

#endif /* ROSETTA_OMNI_CODEX_H */
