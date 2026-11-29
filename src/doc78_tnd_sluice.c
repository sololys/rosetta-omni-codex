/*
 * Rosetta-OMNI-Codex v1.2 — Document 78 Holistic 5-Tuple Cross-Involution
 * & Galvanic Deadtime Consequence Sluice (ISO C11, 0 FPU, 0 Multipliers)
 * =======================================================================
 */

#include "doc78_tnd_sluice.h"

#include <string.h>

#define SIGMA_TAG_NEG  0xD1B54A32D192ED03ULL
#define SIGMA_TAG_ZERO 0x5A5A5A5A5A5A5A5AULL
#define SIGMA_TAG_POS  0xBF58476D1CE4E5B9ULL
#define SIGMA_TAG_BAD  0xDEAD0000DEAD0001ULL

static uint64_t rotl64_exact(uint64_t v, unsigned int s) {
    unsigned int sh = s & 63U;
    if (sh == 0U) {
        return v;
    }
    return (v << sh) | (v >> (64U - sh));
}

uint64_t doc78_arx_mix(uint64_t a, uint64_t b) {
    uint64_t z = a ^ b;
    z += rotl64_exact(z, 27U);
    z ^= rotl64_exact(z, 50U);
    z += 0x9E3779B97F4A7C15ULL;
    return z ^ (z >> 31U);
}

static uint64_t sigma_domain_tag(int32_t sigma) {
    if (sigma == (int32_t)DOC78_CHIRALITY_CATHODIC) {
        return SIGMA_TAG_NEG;
    }
    if (sigma == (int32_t)DOC78_CHIRALITY_HOLD) {
        return SIGMA_TAG_ZERO;
    }
    if (sigma == (int32_t)DOC78_CHIRALITY_ANODIC) {
        return SIGMA_TAG_POS;
    }
    return SIGMA_TAG_BAD ^ (uint64_t)(uint32_t)sigma;
}

doc78_hash256_t doc78_hash_s_rev(const doc78_s_rev_t *s) {
    doc78_hash256_t out = {{0ULL, 0ULL, 0ULL, 0ULL}};
    uint64_t w0, w1, w2, w3;
    int r;

    if (s == NULL) {
        return out;
    }

    w0 = s->x      ^ 0x243F6A8885A308D3ULL;
    w1 = s->theta  ^ 0x13198A2E03707344ULL;
    w2 = s->k_rule ^ 0xA4093822299F31D0ULL;
    w3 = doc78_arx_mix(s->m_mem, sigma_domain_tag(s->sigma));

    for (r = 0; r < 4; ++r) {
        w0 = doc78_arx_mix(w0, w1);
        w1 = doc78_arx_mix(w1, w2);
        w2 = doc78_arx_mix(w2, w3);
        w3 = doc78_arx_mix(w3, w0);
    }

    out.h[0] = w0;
    out.h[1] = w1;
    out.h[2] = w2;
    out.h[3] = w3;
    return out;
}

uint64_t doc78_hash_xor_diff(doc78_hash256_t a, doc78_hash256_t b) {
    return (a.h[0] ^ b.h[0])
         | (a.h[1] ^ b.h[1])
         | (a.h[2] ^ b.h[2])
         | (a.h[3] ^ b.h[3]);
}

doc78_s_rev_t doc78_op_f_plus(doc78_s_rev_t s, uint64_t salt) {
    uint64_t k_bind = doc78_arx_mix(s.k_rule, salt);
    s.x     ^= doc78_arx_mix(s.m_mem, k_bind);
    s.theta ^= doc78_arx_mix(s.x,     k_bind ^ 0x9E3779B97F4A7C15ULL);
    s.m_mem ^= doc78_arx_mix(s.theta, k_bind ^ 0xBF58476D1CE4E5B9ULL);
    return s;
}

doc78_s_rev_t doc78_op_f_minus(doc78_s_rev_t s, uint64_t salt) {
    uint64_t k_bind = doc78_arx_mix(s.k_rule, salt);
    s.m_mem ^= doc78_arx_mix(s.theta, k_bind ^ 0xBF58476D1CE4E5B9ULL);
    s.theta ^= doc78_arx_mix(s.x,     k_bind ^ 0x9E3779B97F4A7C15ULL);
    s.x     ^= doc78_arx_mix(s.m_mem, k_bind);
    return s;
}

doc78_product_state_t doc78_cross_involution(doc78_product_state_t s, uint64_t salt) {
    doc78_product_state_t next;
    next.plus  = doc78_op_f_minus(s.minus, salt);
    next.minus = doc78_op_f_plus(s.plus, salt);
    return next;
}

static int sigma_is_valid_ternary(int32_t sigma) {
    return (sigma == -1 || sigma == 0 || sigma == 1) ? 1 : 0;
}

void doc78_sluice_init(
    doc78_sluice_state_t *st,
    uint64_t protocol_salt,
    uint64_t valid_witness,
    uint64_t max_cycle_budget,
    uint8_t deadtime_cycles
) {
    if (st == NULL) {
        return;
    }
    memset(st, 0, sizeof(*st));
    st->protocol_salt = protocol_salt;
    st->valid_witness = valid_witness;
    st->max_cycle_budget = max_cycle_budget;
    st->deadtime_cycles = deadtime_cycles;
    st->gate_state = (uint8_t)DOC78_GATE_HOLD;
}

void doc78_sluice_step(
    doc78_sluice_state_t *st,
    const doc78_step_in_t *in,
    doc78_step_out_t *out
) {
    doc78_product_state_t s1;
    doc78_product_state_t s1_rx;
    doc78_product_state_t s2;
    uint64_t cyc_pre;
    uint64_t residue_plus;
    uint64_t residue_minus;
    uint64_t hash_diff;
    int sigma_valid;
    int sigma_antiparallel;
    int k_invariant_ok;
    int shoot_through_fault;
    int hard_fault;
    int8_t req_sigma;

    if (out != NULL) {
        memset(out, 0, sizeof(*out));
    }
    if (st == NULL || in == NULL) {
        if (out != NULL) {
            out->gate_state = (uint8_t)DOC78_GATE_KILL;
            out->kill_latched = 1U;
        }
        return;
    }

    /* Stroke 1: S1 = I(S0) */
    s1 = doc78_cross_involution(in->s0, st->protocol_salt);

    /* Physical return bus between Stroke 1 and Stroke 2 */
    s1_rx = s1;
    s1_rx.plus.m_mem  ^= in->bus_fault_plus_m;
    s1_rx.plus.k_rule ^= in->bus_fault_k;

    /* Stroke 2: S2 = I(S1_rx) */
    s2 = doc78_cross_involution(s1_rx, st->protocol_salt);

    cyc_pre = st->cycle_coord;
    if (st->cycle_coord != UINT64_MAX) {
        st->cycle_coord += 1ULL;
    }

    sigma_valid = sigma_is_valid_ternary(in->s0.plus.sigma)
               && sigma_is_valid_ternary(in->s0.minus.sigma);
    sigma_antiparallel = (in->s0.plus.sigma + in->s0.minus.sigma == 0) ? 1 : 0;

    /* Explicit Level-01 physical reset (allowed ONLY at sigma == 0 with canonical token) */
    if (in->l01_reset_stb != 0U) {
        if (in->l01_reset_token == DOC78_L01_RESET_TOKEN
            && sigma_valid != 0
            && sigma_antiparallel != 0
            && in->s0.plus.sigma == 0
            && in->bus_fault_plus_m == 0ULL
            && in->bus_fault_k == 0ULL
            && in->s0.plus.k_rule == in->s0.minus.k_rule) {
            st->kill_latched = 0U;
            st->gate_state = (uint8_t)DOC78_GATE_HOLD;
            st->actuate_enable = 0U;
            st->active_polarity = 0;
            st->last_nonzero_polarity = 0;
            st->deadtime_rem = st->deadtime_cycles;
            st->cycle_coord = 0ULL;
        } else {
            st->kill_latched = 1U;
            st->gate_state = (uint8_t)DOC78_GATE_KILL;
            st->actuate_enable = 0U;
            st->active_polarity = 0;
            st->deadtime_rem = st->deadtime_cycles;
            if (st->kill_event_count != UINT64_MAX) {
                st->kill_event_count += 1ULL;
            }
        }
        if (out != NULL) {
            out->cycle_coord = st->cycle_coord;
            out->s1_plus_x = s1.plus.x;
            out->s1_minus_x = s1.minus.x;
            out->gate_state = st->gate_state;
            out->actuate_enable = st->actuate_enable;
            out->active_polarity = st->active_polarity;
            out->deadtime_rem = st->deadtime_rem;
            out->kill_latched = st->kill_latched;
            out->kill_event_count = st->kill_event_count;
        }
        return;
    }

    k_invariant_ok = (in->s0.plus.k_rule == in->s0.minus.k_rule)
                  && (s2.plus.k_rule == in->s0.plus.k_rule)
                  && (s2.minus.k_rule == in->s0.minus.k_rule);

    residue_plus  = (in->s0.plus.x     ^ s2.plus.x)
                  | (in->s0.plus.theta ^ s2.plus.theta)
                  | (in->s0.plus.m_mem ^ s2.plus.m_mem);
    residue_minus = (in->s0.minus.x     ^ s2.minus.x)
                  | (in->s0.minus.theta ^ s2.minus.theta)
                  | (in->s0.minus.m_mem ^ s2.minus.m_mem);
    hash_diff = doc78_hash_xor_diff(doc78_hash_s_rev(&in->s0.plus), doc78_hash_s_rev(&s2.plus))
              | doc78_hash_xor_diff(doc78_hash_s_rev(&in->s0.minus), doc78_hash_s_rev(&s2.minus));

    req_sigma = sigma_valid ? (int8_t)in->s0.plus.sigma : 0;

    shoot_through_fault =
        ((st->active_polarity == 1 && req_sigma == -1) ||
         (st->active_polarity == -1 && req_sigma == 1)) ? 1 : 0;

    hard_fault = (st->kill_latched != 0U)
              || (sigma_valid == 0)
              || (sigma_antiparallel == 0)
              || (k_invariant_ok == 0)
              || ((residue_plus | residue_minus | hash_diff) != 0ULL)
              || (shoot_through_fault != 0);

    if (hard_fault != 0) {
        if (st->kill_latched == 0U && st->kill_event_count != UINT64_MAX) {
            st->kill_event_count += 1ULL;
        }
        st->kill_latched = 1U;
        st->gate_state = (uint8_t)DOC78_GATE_KILL;
        st->actuate_enable = 0U;
        st->active_polarity = 0;
        st->deadtime_rem = st->deadtime_cycles;
    } else if (cyc_pre > st->max_cycle_budget) {
        st->gate_state = (uint8_t)DOC78_GATE_SAFE_STOP;
        st->actuate_enable = 0U;
        st->active_polarity = 0;
    } else if (req_sigma == 0) {
        st->gate_state = (uint8_t)DOC78_GATE_HOLD;
        st->actuate_enable = 0U;
        st->active_polarity = 0;
        if (st->deadtime_rem > 0U) {
            st->deadtime_rem = (uint8_t)(st->deadtime_rem - 1U);
        }
    } else if ((st->last_nonzero_polarity != 0
                && req_sigma != st->last_nonzero_polarity
                && st->deadtime_rem > 0U)
               || (in->w_ext_token != st->valid_witness)) {
        st->gate_state = (uint8_t)DOC78_GATE_HOLD;
        st->actuate_enable = 0U;
        st->active_polarity = 0;
        if (st->deadtime_rem > 0U) {
            st->deadtime_rem = (uint8_t)(st->deadtime_rem - 1U);
        }
    } else {
        st->gate_state = (uint8_t)DOC78_GATE_OPEN;
        st->actuate_enable = 1U;
        st->active_polarity = req_sigma;
        st->last_nonzero_polarity = req_sigma;
        st->deadtime_rem = st->deadtime_cycles;
    }

    if (out != NULL) {
        out->cycle_coord = st->cycle_coord;
        out->s1_plus_x = s1.plus.x;
        out->s1_minus_x = s1.minus.x;
        out->gate_state = st->gate_state;
        out->actuate_enable = st->actuate_enable;
        out->active_polarity = st->active_polarity;
        out->deadtime_rem = st->deadtime_rem;
        out->kill_latched = st->kill_latched;
        out->kill_event_count = st->kill_event_count;
    }
}
