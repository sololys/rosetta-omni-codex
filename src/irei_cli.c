/*
 * Rosetta-OMNI-Codex v1.3 — Elementary Sluice 25-Vector CLI Runner
 * ================================================================
 */

#include "iks_rfm_etor_ifm_sluice.h"

#include <stdio.h>
#include <string.h>

static irei_step_in_t make_nominal(uint16_t tick) {
    irei_step_in_t v;
    memset(&v, 0, sizeof(v));
    v.tick_in             = tick;
    v.s_a                 = 0xCAFEu;
    v.s_b                 = 0xBABEu;
    v.m_ab                = 0xFFFFu;
    v.m_ba                = 0xFFFFu;
    v.rfm_fault_xor       = 0u;
    v.tag_sym             = 0xA55Au;
    v.tag_ctl             = 0xA55Au;
    v.tag_hw              = 0xA55Au;
    v.cand_ifm_mask       = 0x0005u;
    v.ifm_clear_mask      = 0x0000u;
    v.g_barrier           = -50;
    v.pi_risk             = 120u;
    v.tau_limit           = 500u;
    v.latency_ticks       = 12000u;
    v.paid_heat_krj       = 6000u;
    v.w_ext_id            = 0x1001u;
    v.claim_d2_reversible = 0u;
    v.req_raw_export      = 0u;
    v.l01_reset_stb       = 0u;
    v.l01_token           = 0u;
    return v;
}

int main(void) {
    uint16_t a1 = 0u, b1 = 0u, a2 = 0u, b2 = 0u;
    irei_naive_simultaneous_step(0x1234u, 0x5678u, 0xFFFFu, 0xFFFFu, &a1, &b1);
    irei_naive_simultaneous_step(a1, b1, 0xFFFFu, 0xFFFFu, &a2, &b2);
    if (a2 == 0x1234u) {
        return 1;
    }
    uint32_t fwd = irei_iks_feistel_fwd(0x1234u, 0x5678u, 0xFFFFu, 0xFFFFu);
    uint32_t inv = irei_iks_feistel_inv(fwd, 0xFFFFu, 0xFFFFu);
    if (inv != 0x12345678u) {
        return 1;
    }
    if (irei_landauer_krj(23u) != 65642u) {
        return 1;
    }

    irei_step_in_t vecs[27];
    for (unsigned i = 0u; i < 27u; ++i) {
        vecs[i] = make_nominal((uint16_t)(i + 1u));
    }

    vecs[1].paid_heat_krj        = 5708u;
    vecs[1].w_ext_id             = 0x1001u;
    vecs[2].cand_ifm_mask        = 0x0007u;
    vecs[3].cand_ifm_mask        = 0x0007u;
    vecs[3].w_ext_id             = 0x0000u;
    vecs[4].cand_ifm_mask        = 0x0007u;
    vecs[5].cand_ifm_mask        = 0x0007u;
    vecs[5].w_ext_id             = 0x1002u;
    vecs[5].paid_heat_krj        = 2853u;
    vecs[6].cand_ifm_mask        = 0x0007u;
    vecs[7].cand_ifm_mask        = 0x0007u;
    vecs[7].w_ext_id             = 0x1003u;
    vecs[7].paid_heat_krj        = 2854u;
    vecs[9].rfm_fault_xor        = 0x00000008u;
    vecs[11].l01_reset_stb       = 1u;
    vecs[11].l01_token           = IREI_L01_TOKEN_MAGIC;
    vecs[13].latency_ticks       = 26000u;
    vecs[14].l01_reset_stb       = 1u;
    vecs[14].l01_token           = IREI_L01_TOKEN_MAGIC;
    vecs[15].ifm_clear_mask      = 0x0001u;
    vecs[16].l01_reset_stb       = 1u;
    vecs[16].l01_token           = 0xDEADBEEFu;
    vecs[17].l01_reset_stb       = 1u;
    vecs[17].l01_token           = IREI_L01_TOKEN_MAGIC;
    vecs[18].req_raw_export      = 1u;
    vecs[19].claim_d2_reversible = 1u;
    vecs[19].l01_reset_stb       = 1u;
    vecs[19].l01_token           = IREI_L01_TOKEN_MAGIC;
    vecs[20].l01_reset_stb       = 1u;
    vecs[20].l01_token           = IREI_L01_TOKEN_MAGIC;
    vecs[21].tick_in             = 65534u;
    vecs[22].tick_in             = 65535u;
    vecs[22].m_ab                = 0x5555u;
    vecs[23].tick_in             = 65535u;
    vecs[24].tick_in             = 1u;
    vecs[24].l01_reset_stb       = 1u;
    vecs[24].l01_token           = IREI_L01_TOKEN_MAGIC;
    vecs[25].tick_in             = 50u;
    vecs[25].req_raw_export      = 1u;
    vecs[26].tick_in             = 12u;
    vecs[26].l01_reset_stb       = 1u;
    vecs[26].l01_token           = IREI_L01_TOKEN_MAGIC;

    irei_sluice_state_t st;
    irei_sluice_init(&st);

    for (unsigned i = 0u; i < 27u; ++i) {
        irei_step_out_t out;
        irei_sluice_step(&st, &vecs[i], &out);
        printf(
            "V%02u state=0x%02x mv=%04u p=%u fuse=0x%04x kill=%u trap=%u cnt=%u wal=0x%08x\n",
            i + 1u,
            (unsigned)out.gate_state,
            (unsigned)out.rail_mv,
            (unsigned)out.rfm_p,
            (unsigned)out.ifm_fuse,
            (unsigned)out.kill_latched,
            (unsigned)out.trap_latched,
            (unsigned)out.commit_count,
            (unsigned)out.wal_tag
        );
    }

    irei_sluice_logic_reset(&st);
    if (st.ifm_fuse_q != 0x0007u || st.commit_count != 2u) {
        return 1;
    }
    return 0;
}
