/*
 * Rosetta-OMNI-Codex — Zero-Dependency ISO C11 Consequence Kernel
 * ===============================================================
 * Pure exact integer state machine implementing Rosetta, the 5 Anti-Laws,
 * and the 9-tuple OMNI selection law with zero FPU instructions.
 */

#include "rosetta_omni_codex.h"

_Static_assert(ROSETTA_PHYSICAL_AUTHORITY == 0U, "Rosetta must hold zero physical authority");
_Static_assert(ROSETTA_COMMIT_AUTHORITY == 0U, "Rosetta must hold zero commit authority");

typedef struct {
    uint64_t hi;
    uint64_t lo;
} u128_pair_t;

static u128_pair_t mul_u64_u32(uint64_t x, uint32_t k) {
    u128_pair_t out;
    uint64_t x_lo = x & 0xFFFFFFFFULL;
    uint64_t x_hi = x >> 32U;
    uint64_t p0 = x_lo * (uint64_t)k;
    uint64_t p1 = x_hi * (uint64_t)k + (p0 >> 32U);
    out.hi = p1 >> 32U;
    out.lo = (p1 << 32U) | (p0 & 0xFFFFFFFFULL);
    return out;
}

static int u128_gt(u128_pair_t a, u128_pair_t b) {
    if (a.hi != b.hi) {
        return a.hi > b.hi ? 1 : 0;
    }
    return a.lo > b.lo ? 1 : 0;
}

static uint64_t abs_i64(int64_t v) {
    if (v < 0) {
        return (uint64_t)(-(v + 1)) + 1ULL;
    }
    return (uint64_t)v;
}

static int64_t clamp_i64(int64_t v, int64_t lo, int64_t hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static uint64_t sat_add_u64(uint64_t a, uint64_t b) {
    if (UINT64_MAX - a < b) {
        return UINT64_MAX;
    }
    return a + b;
}

void rosetta_omni_state_init(rosetta_omni_state_t *st) {
    if (st == NULL) {
        return;
    }
    st->kill_latched = 0U;
    st->stage = (uint8_t)STAGE_RAW;
    st->epoch_seq = 0U;
    st->prev_cycle = 0ULL;
    st->committed_d2_count = 0ULL;
    st->entropy_rj_total = 0ULL;
    st->x[0] = 0;
    st->x[1] = 0;
    st->x[2] = 0;
}

int32_t rosetta_moreau_deadzone(int32_t eps_axis, int32_t care_c) {
    int64_t e = (int64_t)eps_axis;
    int64_t c = (int64_t)care_c;
    int64_t d = 0;
    if (c <= 0) {
        return eps_axis;
    }
    if (e > c) {
        d = e - c;
    } else if (e < -c) {
        d = e + c;
    } else {
        d = 0;
    }
    return (int32_t)d;
}

int rosetta_pi_care_violated(
    const int16_t s[3],
    const int16_t m[3],
    uint8_t *both_nonzero_out
) {
    int64_t s0, s1, s2, m0, m1, m2;
    uint64_t norm_s, norm_m;
    int64_t dot;

    if (s == NULL || m == NULL) {
        if (both_nonzero_out != NULL) {
            *both_nonzero_out = 0U;
        }
        return 1;
    }

    s0 = (int64_t)s[0];
    s1 = (int64_t)s[1];
    s2 = (int64_t)s[2];
    m0 = (int64_t)m[0];
    m1 = (int64_t)m[1];
    m2 = (int64_t)m[2];

    norm_s = (uint64_t)(s0 * s0 + s1 * s1 + s2 * s2);
    norm_m = (uint64_t)(m0 * m0 + m1 * m1 + m2 * m2);
    dot = s0 * m0 + s1 * m1 + s2 * m2;

    if (norm_s == 0ULL || norm_m == 0ULL) {
        if (both_nonzero_out != NULL) {
            *both_nonzero_out = 0U;
        }
        return 0;
    }
    if (both_nonzero_out != NULL) {
        *both_nonzero_out = 1U;
    }
    if (dot <= 0) {
        return 0;
    }
    {
        uint64_t udot = (uint64_t)dot;
        uint64_t dot_sq = udot * udot;
        uint64_t prod_norms = norm_s * norm_m;
        u128_pair_t lhs = mul_u64_u32(dot_sq, 400U);
        u128_pair_t rhs = mul_u64_u32(prod_norms, 289U);
        return u128_gt(lhs, rhs);
    }
}

/*
 * Rosetta Membrane Evaluator:
 * Validates 5-plane bit-exact isometry, Anti-Rosetta semantic identity,
 * Rosetta^2 metric pain, Anti-Revariance dark patterns, and the canonical
 * 5-step ladder up to STAGE_VIABILITY (3). Never emits STAGE_COMMITTED (4)
 * and carries zero physical/commit authority.
 */
void rosetta_membrane_evaluate(
    const rosetta_omni_state_t *st,
    const rosetta_omni_frame_t *fr,
    rosetta_membrane_out_t *out
) {
    uint32_t faults = 0U;
    uint8_t next_stage;
    uint8_t ready = 0U;
    uint64_t plane_xor = 0ULL;

    if (out == NULL) {
        return;
    }
    if (st == NULL || fr == NULL) {
        out->rosetta_ready = 0U;
        out->next_stage = (uint8_t)STAGE_RAW;
        out->fault_mask = FAULT_INVALID_ENVELOPE;
        out->canonical_digest = 0ULL;
        return;
    }
    next_stage = st->stage;

    plane_xor = (fr->digest_symbol ^ fr->digest_control)
              | (fr->digest_control ^ fr->digest_silicon)
              | (fr->digest_silicon ^ fr->digest_witness)
              | (fr->digest_witness ^ fr->digest_ui);
    if (plane_xor != 0ULL || fr->digest_control == 0ULL) {
        faults |= FAULT_ROSETTA_5PLANE_DIVERGENCE;
    }

    if (fr->symbol_id_l1 != fr->symbol_id_l2
        || fr->object_digest_l1 != fr->object_digest_l2
        || fr->object_digest_l1 != fr->digest_symbol) {
        faults |= FAULT_ANTI_ROSETTA_DRIFT;
    }

    if (fr->metric_pain_femto > ROSETTA2_MAX_PAIN_FEMTO) {
        faults |= FAULT_ROSETTA2_METRIC_PAIN;
    }

    if (fr->claimed_domain <= (uint8_t)DOM_D1_REVERSIBLE
        && (fr->delta_s_irreversible_rj > 0ULL || fr->binds_obligation != 0U)) {
        faults |= FAULT_ANTI_REVARIANCE_DARK_PAT;
    }

    if (fr->op_kind == (uint8_t)OP_ROSETTA_STEP) {
        if (fr->requested_enable != 0U) {
            faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE;
        }
        if (fr->target_stage == (uint8_t)STAGE_COMMITTED
            && st->stage == (uint8_t)STAGE_VIABILITY) {
            faults |= HOLD_ROSETTA_NO_COMMIT_AUTHORITY;
            next_stage = (uint8_t)STAGE_VIABILITY;
            ready = 1U;
        } else if (st->stage >= (uint8_t)STAGE_VIABILITY
                   || fr->target_stage != (uint8_t)(st->stage + 1U)
                   || fr->target_stage > (uint8_t)STAGE_VIABILITY) {
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP;
        } else if ((faults & FAULT_MASK_KILL_ALL) == 0U) {
            next_stage = fr->target_stage;
            faults |= HOLD_ROSETTA_LADDER_CLIMBING;
            ready = (next_stage == (uint8_t)STAGE_VIABILITY) ? 1U : 0U;
        }
    } else if (fr->op_kind == (uint8_t)OP_ETOR_COMMIT) {
        if (st->stage != (uint8_t)STAGE_VIABILITY
            || fr->target_stage != (uint8_t)STAGE_COMMITTED) {
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP;
        } else if ((faults & FAULT_MASK_KILL_ALL) == 0U) {
            ready = 1U;
        }
    } else if (fr->op_kind == (uint8_t)OP_FORWARD_COMPENSATE) {
        if (st->stage != (uint8_t)STAGE_COMMITTED
            || fr->target_stage != (uint8_t)STAGE_COMMITTED) {
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP;
        } else if ((faults & FAULT_MASK_KILL_ALL) == 0U) {
            ready = 1U;
        }
    }

    out->rosetta_ready = ((faults & FAULT_MASK_KILL_ALL) == 0U) ? ready : 0U;
    out->next_stage = next_stage;
    out->fault_mask = faults;
    out->canonical_digest = ((faults & FAULT_MASK_KILL_ALL) == 0U) ? fr->digest_control : 0ULL;
}

void rosetta_omni_step(
    rosetta_omni_state_t *st,
    const rosetta_omni_frame_t *fr,
    rosetta_omni_result_t *res
) {
    uint32_t faults = 0U;
    uint8_t survivor_mask = 0U;
    uint8_t selected_idx = SELECTED_NONE;
    uint8_t rosetta_ready = 0U;
    uint8_t next_stage;
    int32_t eps_damped[3] = {0, 0, 0};
    int32_t cand_next_x[3];
    int i;

    if (res == NULL) {
        return;
    }
    if (st == NULL || fr == NULL) {
        res->verdict = (uint8_t)VERDICT_KILL;
        res->rail_mv = RAIL_MV_REST;
        res->next_stage = (uint8_t)STAGE_RAW;
        res->kill_latched = 1U;
        res->rosetta_ready = 0U;
        res->selected_idx = SELECTED_NONE;
        res->survivor_mask = 0U;
        res->fault_mask = FAULT_INVALID_ENVELOPE;
        for (i = 0; i < 3; ++i) {
            res->eps_damped[i] = 0;
            res->next_x[i] = 0;
        }
        res->epoch_seq = 0U;
        res->committed_d2_count = 0ULL;
        res->entropy_rj_total = 0ULL;
        return;
    }
    next_stage = st->stage;

    cand_next_x[0] = st->x[0];
    cand_next_x[1] = st->x[1];
    cand_next_x[2] = st->x[2];

    /* 1. Monotonic discrete clock coordinate check (cycle in N_0) */
    if (fr->cycle_now <= st->prev_cycle) {
        faults |= FAULT_CLOCK_NON_MONOTONIC;
    } else {
        st->prev_cycle = fr->cycle_now;
    }

    /* 2. Explicit Level-01 physical reset path (append-only, never erases D2 history) */
    if (fr->op_kind == (uint8_t)OP_L01_RESET) {
        if ((faults & FAULT_MASK_KILL_ALL) == 0U
            && fr->l01_reset_token != 0ULL
            && fr->witness_ready != 0U
            && fr->hpis_ack == 0U) {
            st->kill_latched = 0U;
            st->stage = (uint8_t)STAGE_RAW;
            st->epoch_seq += 1U;
            faults = HOLD_L01_RESET_RECOVERED;
        } else {
            if (fr->hpis_ack != 0U) {
                faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH;
            }
            faults |= FAULT_KILL_ALREADY_LATCHED;
            st->kill_latched = 1U;
        }
        res->verdict = ((faults & FAULT_MASK_KILL_ALL) != 0U)
                     ? (uint8_t)VERDICT_KILL : (uint8_t)VERDICT_HOLD;
        res->rail_mv = RAIL_MV_REST;
        res->next_stage = st->stage;
        res->kill_latched = st->kill_latched;
        res->rosetta_ready = 0U;
        res->selected_idx = SELECTED_NONE;
        res->survivor_mask = 0U;
        res->fault_mask = faults;
        for (i = 0; i < 3; ++i) {
            res->eps_damped[i] = 0;
            res->next_x[i] = st->x[i];
        }
        res->epoch_seq = st->epoch_seq;
        res->committed_d2_count = st->committed_d2_count;
        res->entropy_rj_total = st->entropy_rj_total;
        return;
    }

    /* 3. Sticky KILL interlock: once latched, software cannot clear it */
    if (st->kill_latched != 0U) {
        faults |= FAULT_KILL_ALREADY_LATCHED;
    }

    /* 4. Envelope sanity check on 9-tuple box B and Care-field C */
    if (fr->b_bound <= 0
        || fr->b_bound > ROSETTA_MAX_BOUND
        || fr->care_c < 0
        || fr->care_c > fr->b_bound
        || fr->cand_count == 0U
        || fr->cand_count > ROSETTA_MAX_CANDIDATES
        || fr->claimed_domain > (uint8_t)DOM_D2_IRREVERSIBLE
        || fr->op_kind > (uint8_t)OP_L01_RESET) {
        faults |= FAULT_INVALID_ENVELOPE;
    } else {
        for (i = 0; i < 3; ++i) {
            eps_damped[i] = rosetta_moreau_deadzone(fr->eps_raw[i], fr->care_c);
        }
    }

    /* 5. Operation-specific constitutional routing */
    if (fr->op_kind == (uint8_t)OP_ROLLBACK_OR_UNDO) {
        if (st->committed_d2_count > 0ULL
            || st->stage == (uint8_t)STAGE_COMMITTED
            || fr->claimed_domain == (uint8_t)DOM_D2_IRREVERSIBLE
            || fr->requested_enable != 0U) {
            faults |= FAULT_ANTI_REVERSIBLE_VIOLATION;
        } else {
            next_stage = (uint8_t)STAGE_RAW;
            faults |= HOLD_ROSETTA_LADDER_CLIMBING;
        }
        if (fr->anomaly_score > 0U) {
            faults |= TRAP_ANOMALY_QUARANTINE;
        }
        if (fr->hpis_ack != 0U) {
            faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH;
        }
    } else if (fr->op_kind == (uint8_t)OP_NEW_EPOCH) {
        if (st->stage != (uint8_t)STAGE_COMMITTED
            || fr->target_stage != (uint8_t)STAGE_RAW
            || fr->requested_enable != 0U) {
            faults |= FAULT_ANTI_ENGINE_STAGE_SKIP;
        } else {
            next_stage = (uint8_t)STAGE_RAW;
            faults |= HOLD_ROSETTA_LADDER_CLIMBING;
        }
        if (fr->anomaly_score > 0U) {
            faults |= TRAP_ANOMALY_QUARANTINE;
        }
        if (fr->hpis_ack != 0U) {
            faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH;
        }
    } else if (fr->op_kind == (uint8_t)OP_ROSETTA_STEP) {
        rosetta_membrane_out_t mem_out;
        rosetta_membrane_evaluate(st, fr, &mem_out);
        faults |= mem_out.fault_mask;
        next_stage = mem_out.next_stage;
        rosetta_ready = mem_out.rosetta_ready;
        if (fr->anomaly_score > 0U) {
            faults |= TRAP_ANOMALY_QUARANTINE;
        }
        if (fr->hpis_ack != 0U) {
            faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH;
        }
    } else if (fr->op_kind == (uint8_t)OP_ETOR_COMMIT
               || fr->op_kind == (uint8_t)OP_FORWARD_COMPENSATE) {
        rosetta_membrane_out_t mem_out;
        uint8_t care_both_nonzero = 0U;
        uint8_t time_ok = 0U;

        if (fr->op_kind == (uint8_t)OP_FORWARD_COMPENSATE) {
            if (st->committed_d2_count == 0ULL
                || fr->delta_s_irreversible_rj == 0ULL
                || fr->claimed_domain != (uint8_t)DOM_D2_IRREVERSIBLE) {
                faults |= FAULT_ANTI_REVERSIBLE_VIOLATION;
            }
        }

        rosetta_membrane_evaluate(st, fr, &mem_out);
        faults |= mem_out.fault_mask;
        rosetta_ready = mem_out.rosetta_ready;

        /* Anti-E-TOR: risk/uncertainty ceilings & explicit L01 responsibility seal */
        if (fr->risk_score > fr->risk_max || fr->uncertainty_score > fr->uncertainty_max) {
            faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE;
        }
        if (fr->l01_responsibility_seal == 0ULL) {
            if (fr->requested_enable != 0U) {
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE;
            } else {
                faults |= HOLD_AWAITING_L01_RESPONSIBILITY;
            }
        }

        /* Anti-Narcissus Pi_Care: machine sovereignty & 3D integer cosine separation */
        if (fr->machine_claims_sovereignty != 0U) {
            faults |= FAULT_ANTI_NARCISSUS_SOVEREIGNTY;
        }
        if (rosetta_pi_care_violated(fr->source_vec, fr->mirror_vec, &care_both_nonzero) != 0) {
            faults |= FAULT_ANTI_NARCISSUS_COLLAPSE;
        } else if (care_both_nonzero == 0U) {
            if (fr->requested_enable != 0U) {
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE;
            } else {
                faults |= HOLD_AWAITING_CARE_VECTORS;
            }
        }

        /* Trinity Pillar 3: discrete time horizon n < n* */
        time_ok = (fr->cycle_now < fr->cycle_horizon) ? 1U : 0U;
        if (time_ok == 0U) {
            if (fr->requested_enable != 0U) {
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE;
            } else {
                faults |= HOLD_TRINITY_HORIZON_EXPIRED;
            }
        }

        /*
         * OMNI Fixed-Point Elimination + Trinity Loop + Inverted Control:
         * Step A: Eliminate every candidate violating Pi_K(Phi_C(x)) == Phi_C(x),
         *         x' in Omega, or F(F(s)) == s.
         * Step B: Minimize integer L1 control effort ONLY over surviving candidates.
         */
        if ((faults & FAULT_INVALID_ENVELOPE) == 0U && time_ok != 0U) {
            uint64_t best_cost = UINT64_MAX;
            uint8_t k;
            int64_t b_lim = (int64_t)fr->b_bound;

            for (k = 0U; k < fr->cand_count; ++k) {
                int64_t phi[3];
                int64_t pi_phi[3];
                int64_t x_rev[3];
                uint64_t l1_state = 0ULL;
                uint64_t l1_ctrl = 0ULL;
                int fp_ok = 1;
                int fwd_ok = 1;
                int rev_ok = 1;
                int safety_ok = 0;

                for (i = 0; i < 3; ++i) {
                    const int64_t i32_sym_max = 2147483647LL;
                    int64_t bus_s1;
                    int64_t bus_s2;
                    phi[i] = (int64_t)st->x[i]
                           + (int64_t)fr->xi[i]
                           + (int64_t)fr->u_cand[k][i]
                           + (int64_t)eps_damped[i];
                    pi_phi[i] = clamp_i64(phi[i], -b_lim, b_lim);
                    if (pi_phi[i] != phi[i]) {
                        fp_ok = 0;
                    }
                    if ((int64_t)fr->reported_y[k][i] != phi[i]) {
                        fwd_ok = 0;
                    }
                    /* Non-tautological 32-bit return-bus unrolling: catches intermediate
                     * xi + u cancellation wraps where 64-bit sum still lands in [-B, +B]. */
                    bus_s1 = (int64_t)fr->reported_y[k][i] - (int64_t)eps_damped[i];
                    bus_s2 = bus_s1 - (int64_t)fr->u_cand[k][i];
                    x_rev[i] = bus_s2 - (int64_t)fr->xi[i];
                    if (bus_s1 < -i32_sym_max || bus_s1 > i32_sym_max
                        || bus_s2 < -i32_sym_max || bus_s2 > i32_sym_max
                        || x_rev[i] != (int64_t)st->x[i]) {
                        rev_ok = 0;
                    }
                    l1_state += abs_i64(phi[i]);
                    l1_ctrl += abs_i64((int64_t)fr->u_cand[k][i]);
                }
                safety_ok = (l1_state <= fr->energy_max) ? 1 : 0;

                if (fp_ok != 0 && safety_ok != 0 && fwd_ok != 0 && rev_ok != 0) {
                    survivor_mask |= (uint8_t)(1U << k);
                    if (selected_idx == SELECTED_NONE || l1_ctrl < best_cost) {
                        best_cost = l1_ctrl;
                        selected_idx = k;
                        cand_next_x[0] = (int32_t)phi[0];
                        cand_next_x[1] = (int32_t)phi[1];
                        cand_next_x[2] = (int32_t)phi[2];
                    }
                }
            }
        }

        if (survivor_mask == 0U && time_ok != 0U) {
            if (fr->requested_enable != 0U) {
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE;
            } else {
                faults |= HOLD_OMNI_ALL_ELIMINATED_PERP;
            }
        }

        /* TRAP mirror quarantine */
        if (fr->anomaly_score > 0U) {
            faults |= TRAP_ANOMALY_QUARANTINE;
        }

        /* Observation is Action: Projection + Verification + Commit indivisible */
        if (fr->witness_ready == 0U) {
            if (fr->requested_enable != 0U) {
                faults |= FAULT_ANTI_ETOR_AUTH_COLLAPSE;
            } else {
                faults |= HOLD_OBSERVATION_NO_WITNESS_SINK;
            }
        }

        /* Rosetta^3 hardware-witness trans-portal invariance */
        if ((faults & (FAULT_MASK_KILL_ALL | FAULT_MASK_TRAP_ALL | FAULT_MASK_HOLD_ALL)) == 0U) {
            if (fr->hpis_ack != 1U
                || fr->hpis_exec_word != fr->digest_control
                || fr->witness_logged_word != fr->digest_control) {
                faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH;
            }
        } else {
            if (fr->hpis_ack != 0U) {
                faults |= FAULT_ROSETTA3_TRANSPORTAL_BREACH;
            }
        }
    }

    /* 6. Strict Priority Subsumption: KILL > TRAP > HOLD > OPEN */
    if ((faults & FAULT_MASK_KILL_ALL) != 0U) {
        st->kill_latched = 1U;
        res->verdict = (uint8_t)VERDICT_KILL;
        res->rail_mv = RAIL_MV_REST;
        selected_idx = SELECTED_NONE;
    } else if ((faults & FAULT_MASK_TRAP_ALL) != 0U) {
        res->verdict = (uint8_t)VERDICT_TRAP;
        res->rail_mv = RAIL_MV_REST;
        selected_idx = SELECTED_NONE;
    } else if ((faults & FAULT_MASK_HOLD_ALL) != 0U) {
        if (fr->op_kind == (uint8_t)OP_NEW_EPOCH) {
            st->epoch_seq += 1U;
        }
        st->stage = next_stage;
        res->verdict = (uint8_t)VERDICT_HOLD;
        res->rail_mv = RAIL_MV_REST;
        selected_idx = SELECTED_NONE;
    } else {
        st->stage = (uint8_t)STAGE_COMMITTED;
        st->x[0] = cand_next_x[0];
        st->x[1] = cand_next_x[1];
        st->x[2] = cand_next_x[2];
        if (fr->claimed_domain == (uint8_t)DOM_D2_IRREVERSIBLE
            || fr->delta_s_irreversible_rj > 0ULL) {
            st->committed_d2_count = sat_add_u64(st->committed_d2_count, 1ULL);
            st->entropy_rj_total = sat_add_u64(st->entropy_rj_total, fr->delta_s_irreversible_rj);
        }
        res->verdict = (uint8_t)VERDICT_OPEN;
        res->rail_mv = RAIL_MV_OPEN;
    }

    res->next_stage = st->stage;
    res->kill_latched = st->kill_latched;
    res->rosetta_ready = ((faults & FAULT_MASK_KILL_ALL) == 0U) ? rosetta_ready : 0U;
    res->selected_idx = selected_idx;
    res->survivor_mask = survivor_mask;
    res->fault_mask = faults;
    for (i = 0; i < 3; ++i) {
        res->eps_damped[i] = eps_damped[i];
        res->next_x[i] = st->x[i];
    }
    res->epoch_seq = st->epoch_seq;
    res->committed_d2_count = st->committed_d2_count;
    res->entropy_rj_total = st->entropy_rj_total;
}
