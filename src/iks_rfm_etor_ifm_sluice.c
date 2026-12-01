/*
 * Rosetta-OMNI-Codex v1.3 — Elementary Consequence Sluice Chain (C11 Kernel)
 * ==========================================================================
 */

#include "iks_rfm_etor_ifm_sluice.h"

static uint16_t irei_rotl16_5(uint16_t v) {
    return (uint16_t)((uint16_t)(v << 5) | (uint16_t)(v >> 11));
}

static uint16_t irei_rotl16_11(uint16_t v) {
    return (uint16_t)((uint16_t)(v << 11) | (uint16_t)(v >> 5));
}

static uint32_t irei_rotl32_7(uint32_t v) {
    return (v << 7) | (v >> 25);
}

static uint16_t irei_popcount16(uint16_t x) {
    uint16_t c = 0u;
    for (unsigned i = 0u; i < 16u; ++i) {
        c = (uint16_t)(c + (uint16_t)((x >> i) & 1u));
    }
    return c;
}

void irei_naive_simultaneous_step(
    uint16_t s_a,
    uint16_t s_b,
    uint16_t m_ab,
    uint16_t m_ba,
    uint16_t *out_a,
    uint16_t *out_b
) {
    *out_a = (uint16_t)(s_a ^ (uint16_t)(s_b & m_ba));
    *out_b = (uint16_t)(s_b ^ (uint16_t)(s_a & m_ab));
}

uint32_t irei_iks_feistel_fwd(
    uint16_t s_a,
    uint16_t s_b,
    uint16_t m_ab,
    uint16_t m_ba
) {
    uint16_t t_a = (uint16_t)(s_a ^ irei_rotl16_5((uint16_t)(s_b & m_ba)));
    uint16_t t_b = (uint16_t)(s_b ^ irei_rotl16_11((uint16_t)(t_a & m_ab)));
    return ((uint32_t)t_a << 16) | (uint32_t)t_b;
}

uint32_t irei_iks_feistel_inv(
    uint32_t packed_t,
    uint16_t m_ab,
    uint16_t m_ba
) {
    uint16_t r_a = (uint16_t)(packed_t >> 16);
    uint16_t r_b = (uint16_t)(packed_t & 0xFFFFu);
    uint16_t u_b = (uint16_t)(r_b ^ irei_rotl16_11((uint16_t)(r_a & m_ab)));
    uint16_t u_a = (uint16_t)(r_a ^ irei_rotl16_5((uint16_t)(u_b & m_ba)));
    return ((uint32_t)u_a << 16) | (uint32_t)u_b;
}

uint32_t irei_landauer_krj(uint16_t n_bits) {
    uint32_t b = (uint32_t)n_bits;
    return (b << 11) + (b << 9) + (b << 8) + (b << 5) + (b << 2) + (b << 1);
}

void irei_sluice_init(irei_sluice_state_t *st) {
    st->last_tick     = 0u;
    st->rfm_a         = 0u;
    st->rfm_b         = 0u;
    st->m_ab_q        = 0u;
    st->m_ba_q        = 0u;
    st->rfm_p         = 0u;
    st->rosetta_tag_q = 0u;
    st->cand_ifm_q    = 0u;
    st->ifm_fuse_q    = 0u;
    st->kill_latched  = 0u;
    st->trap_latched  = 0u;
    st->commit_count  = 0u;
    st->wal_tag       = IREI_WAL_GENESIS_TAG;
}

void irei_sluice_logic_reset(irei_sluice_state_t *st) {
    st->rfm_a         = 0u;
    st->rfm_b         = 0u;
    st->m_ab_q        = 0u;
    st->m_ba_q        = 0u;
    st->rfm_p         = 0u;
    st->rosetta_tag_q = 0u;
    st->cand_ifm_q    = 0u;
}

void irei_sluice_step(
    irei_sluice_state_t *st,
    const irei_step_in_t *in,
    irei_step_out_t *out
) {
    uint8_t l01_ok    = ((in->l01_reset_stb != 0u) && (in->l01_token == IREI_L01_TOKEN_MAGIC)) ? 1u : 0u;
    uint8_t bad_rc102 = (in->claim_d2_reversible != 0u) ? 1u : 0u;
    uint8_t bad_raw   = (in->req_raw_export != 0u) ? 1u : 0u;
    uint8_t bad_ros   = ((in->tag_sym != in->tag_ctl) ||
                         (in->tag_ctl != in->tag_hw) ||
                         ((st->rfm_p == 1u) && (in->tag_sym != st->rosetta_tag_q))) ? 1u : 0u;
    uint8_t bad_ifm   = ((in->ifm_clear_mask & st->ifm_fuse_q) != 0u) ? 1u : 0u;
    uint8_t bad_p1_k  = ((st->rfm_p == 1u) &&
                         ((in->g_barrier >= 0) || (in->latency_ticks > IREI_LAT_LOCKED_MAX))) ? 1u : 0u;

    uint8_t non_tick_kill = (uint8_t)(bad_rc102 | bad_raw | bad_ros | bad_ifm | bad_p1_k);
    uint8_t l01_tick_ok   = (in->tick_in > st->last_tick) ||
                            ((st->last_tick == 0xFFFFu) && (in->tick_in == 1u));
    uint8_t l01_reepoch   = (l01_ok != 0u) && (non_tick_kill == 0u) && (l01_tick_ok != 0u) &&
                            ((st->kill_latched != 0u) || (st->trap_latched != 0u) || (st->last_tick == 0xFFFFu));

    uint8_t bad_tick  = ((!l01_reepoch) && (in->tick_in <= st->last_tick)) ? 1u : 0u;
    uint8_t hard_kill = (uint8_t)(non_tick_kill | bad_tick);

    uint8_t out_state = IREI_GATE_HOLD;
    uint8_t actuate   = 0u;

    if (l01_reepoch != 0u) {
        uint32_t l01_mix = st->wal_tag ^ IREI_L01_TOKEN_MAGIC ^
                           (((uint32_t)st->commit_count << 16) | (uint32_t)in->tick_in);
        st->wal_tag      = irei_rotl32_7(l01_mix) + (uint32_t)st->ifm_fuse_q;
        st->last_tick    = in->tick_in;
        st->kill_latched = 0u;
        st->trap_latched = 0u;
        st->rfm_p        = 0u;
        out_state        = IREI_GATE_HOLD;
    } else {
        if (bad_tick == 0u) {
            st->last_tick = in->tick_in;
        }

        if (hard_kill != 0u) {
            st->kill_latched = 1u;
            st->rfm_p        = 0u;
            out_state        = IREI_GATE_KILL;
        } else if (st->kill_latched != 0u) {
            out_state = IREI_GATE_KILL;
        } else if (st->trap_latched != 0u) {
            out_state = IREI_GATE_TRAP;
        } else if (st->rfm_p == 0u) {
            st->rfm_a         = ((uint32_t)in->s_a << 16) | (uint32_t)in->s_b;
            st->rfm_b         = irei_iks_feistel_fwd(in->s_a, in->s_b, in->m_ab, in->m_ba);
            st->m_ab_q        = in->m_ab;
            st->m_ba_q        = in->m_ba;
            st->rosetta_tag_q = in->tag_sym;
            st->cand_ifm_q    = in->cand_ifm_mask;
            st->rfm_p         = 1u;
            out_state         = IREI_GATE_HOLD;
        } else {
            uint8_t mask_tamper = ((in->m_ab != st->m_ab_q) || (in->m_ba != st->m_ba_q)) ? 1u : 0u;
            uint32_t rx_b       = st->rfm_b ^ in->rfm_fault_xor;
            uint32_t rec        = irei_iks_feistel_inv(rx_b, st->m_ab_q, st->m_ba_q);
            st->rfm_p = 0u;

            if ((mask_tamper != 0u) || (rec != st->rfm_a)) {
                st->trap_latched = 1u;
                out_state        = IREI_GATE_TRAP;
            } else if ((in->latency_ticks > IREI_LAT_ACTIVE_MAX) || (in->pi_risk >= in->tau_limit)) {
                st->trap_latched = 1u;
                out_state        = IREI_GATE_TRAP;
            } else {
                uint16_t delta_ifm = (uint16_t)(st->cand_ifm_q & (uint16_t)(~st->ifm_fuse_q));
                uint16_t delta_pop = irei_popcount16(delta_ifm);
                uint32_t req_heat  = irei_landauer_krj(delta_pop);

                if ((in->w_ext_id == 0u) || ((uint32_t)in->paid_heat_krj < req_heat) || (st->commit_count == 0xFFFFu)) {
                    out_state = IREI_GATE_HOLD;
                } else {
                    uint16_t fuse_next = (uint16_t)(st->ifm_fuse_q | delta_ifm);
                    uint32_t tag_pack  = ((uint32_t)st->rosetta_tag_q << 16) | (uint32_t)fuse_next;
                    uint32_t mix_in    = st->wal_tag ^ st->rfm_a ^ tag_pack;
                    st->ifm_fuse_q   = fuse_next;
                    st->commit_count = (uint16_t)(st->commit_count + 1u);
                    st->wal_tag      = irei_rotl32_7(mix_in) + (uint32_t)in->w_ext_id;
                    out_state        = IREI_GATE_OPEN;
                    actuate          = 1u;
                }
            }
        }
    }

    out->gate_state   = out_state;
    out->rail_mv      = actuate ? 5000u : 0u;
    out->rfm_p        = st->rfm_p;
    out->ifm_fuse     = st->ifm_fuse_q;
    out->kill_latched = st->kill_latched;
    out->trap_latched = st->trap_latched;
    out->commit_count = st->commit_count;
    out->wal_tag      = st->wal_tag;
}
