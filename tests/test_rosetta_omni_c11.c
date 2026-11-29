/*
 * Standalone ISO C11 Unit & SHA-256 fsync WAL Test Suite
 * ======================================================
 */

#include "rosetta_omni_codex.h"
#include "rosetta_hw_primitives.h"
#include "sha256_ledger.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void test_sha256_known_vector(void) {
    const char *msg = "abc";
    uint8_t dig[32];
    char hex[65];
    rosetta_sha256_bytes((const uint8_t *)msg, 3U, dig);
    rosetta_hex_encode32(dig, hex);
    assert(strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);
}

static void test_pi_care_geometry(void) {
    uint8_t nonzero = 0U;
    /* Zero rest does not trigger false KILL */
    const int16_t z[3] = {0, 0, 0};
    const int16_t s[3] = {20, 0, 0};
    const int16_t m_pass[3] = {17, 11, 0}; /* 400*340^2 = 46,240,000 <= 289*400*410 = 47,396,000 */
    const int16_t m_kill[3] = {17, 10, 0}; /* 400*340^2 = 46,240,000 >  289*400*389 = 44,968,400 */
    const int16_t s_col[3]  = {100, 0, 0};
    const int16_t m_col[3]  = {136, 0, 0}; /* collinear scaled echo */
    const int16_t m_max[3]  = {32767, 32767, 32767}; /* full int16_t range without overflow */

    assert(rosetta_pi_care_violated(z, s, &nonzero) == 0 && nonzero == 0U);
    assert(rosetta_pi_care_violated(s, m_pass, &nonzero) == 0 && nonzero == 1U);
    assert(rosetta_pi_care_violated(s, m_kill, &nonzero) == 1 && nonzero == 1U);
    assert(rosetta_pi_care_violated(s_col, m_col, &nonzero) == 1 && nonzero == 1U);
    assert(rosetta_pi_care_violated(m_max, m_max, &nonzero) == 1 && nonzero == 1U);
}

static void test_moreau_deadzone_symmetry(void) {
    assert(rosetta_moreau_deadzone(0, 5) == 0);
    assert(rosetta_moreau_deadzone(5, 5) == 0);
    assert(rosetta_moreau_deadzone(-5, 5) == 0);
    assert(rosetta_moreau_deadzone(9, 5) == 4);
    assert(rosetta_moreau_deadzone(-9, 5) == -4);
}

static void test_wal_append_and_tamper_detection(void) {
    const char *wal_path = "/tmp/rosetta_omni_c11_test.wal";
    rosetta_wal_tip_t tip;
    rosetta_omni_state_t st;
    rosetta_omni_frame_t fr;
    rosetta_omni_result_t res;
    uint64_t count = 0ULL;
    FILE *fp;

    (void)unlink(wal_path);
    rosetta_wal_tip_init(&tip);
    rosetta_omni_state_init(&st);
    memset(&fr, 0, sizeof(fr));
    fr.op_kind = (uint8_t)OP_ROSETTA_STEP;
    fr.target_stage = (uint8_t)STAGE_ESTIMATE;
    fr.witness_ready = 1U;
    fr.cand_count = 1U;
    fr.risk_max = 100U;
    fr.uncertainty_max = 100U;
    fr.symbol_id_l1 = 1U;
    fr.symbol_id_l2 = 1U;
    fr.object_digest_l1 = 0x1234ULL;
    fr.object_digest_l2 = 0x1234ULL;
    fr.digest_symbol = 0x1234ULL;
    fr.digest_control = 0x1234ULL;
    fr.digest_silicon = 0x1234ULL;
    fr.digest_witness = 0x1234ULL;
    fr.digest_ui = 0x1234ULL;
    fr.b_bound = 100;
    fr.energy_max = 300ULL;
    fr.care_c = 5;
    fr.cycle_horizon = 1000ULL;

    fr.cycle_now = 1ULL;
    rosetta_omni_step(&st, &fr, &res);
    assert(rosetta_wal_append_fsync(wal_path, &tip, 1ULL, &res) == 0);

    fr.cycle_now = 2ULL;
    fr.target_stage = (uint8_t)STAGE_STRUCT;
    rosetta_omni_step(&st, &fr, &res);
    assert(rosetta_wal_append_fsync(wal_path, &tip, 2ULL, &res) == 0);

    assert(rosetta_wal_verify_file(wal_path, &count) == 0);
    assert(count == 2ULL);

    /* Corrupt a single byte in the middle of the WAL file and verify failure */
    fp = fopen(wal_path, "r+");
    assert(fp != NULL);
    assert(fseek(fp, 12L, SEEK_SET) == 0);
    assert(fputc('9', fp) != EOF);
    assert(fclose(fp) == 0);

    assert(rosetta_wal_verify_file(wal_path, &count) != 0);
    (void)unlink(wal_path);
}

static void test_adversarial_hardening_regressions(void) {
    /* 1. Full 64-bit l01_seal_tag binding in Wire64 (zero upper-byte collision) */
    {
        rosetta_wire_gate_t g1, g2;
        rosetta_wire_req_t r;
        uint64_t sw = 0x1122334455667788ULL;
        uint32_t fk = 0xAABBCCDDU;
        uint64_t lw = rosetta_feistel64_involution(sw, fk);

        rosetta_wire_gate_init(&g1);
        rosetta_wire_gate_init(&g2);
        memset(&r, 0, sizeof(r));
        r.cycle_n = 1ULL;
        r.n_star_limit = 10ULL;
        r.state_word = sw;
        r.rx_loopback_word = lw;
        r.feistel_key32 = fk;
        r.integrity_num = 1000U;
        r.integrity_den = 1000U;
        r.requested_mv = 5000U;
        r.pillar_id = PILLAR_II_LEDGER_COMMIT;
        r.l01_warrant_ok = 1U;
        r.hw_readback_ok = 1U;

        r.l01_seal_tag = 0x0100000000000000ULL;
        assert(rosetta_wire_gate_dispatch(&g1, &r) == VERDICT_OPEN);
        r.l01_seal_tag = 0x0200000000000000ULL;
        assert(rosetta_wire_gate_dispatch(&g2, &r) == VERDICT_OPEN);
        assert(memcmp(g1.chain_sha256, g2.chain_sha256, 32U) != 0);

        /* Overvoltage (>5000 mV) or >100% integrity ratio must trip monotone KILL */
        r.cycle_n = 2ULL;
        r.requested_mv = 6000U;
        assert(rosetta_wire_gate_dispatch(&g1, &r) == VERDICT_KILL);
        assert(g1.monotone_kill_fuse == 1U);

        r.requested_mv = 5000U;
        r.integrity_num = 1001U;
        assert(rosetta_wire_gate_dispatch(&g2, &r) == VERDICT_KILL);
        assert(g2.monotone_kill_fuse == 1U);
    }

    /* 2. WHT8 adversarial INT64_MAX / INT64_MIN / INT32_MIN under UBSan (0 UB!) */
    {
        const int32_t x_ok[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        const int32_t x_huge[8] = {INT32_MIN, INT32_MAX, 0, 0, 0, 0, 0, 0};
        const int64_t f_adv[8] = {INT64_MAX, INT64_MIN, 0, 0, 0, 0, 0, 0};
        assert(rosetta_wht8_roundtrip_and_parseval(x_ok, f_adv) == 0);
        assert(rosetta_wht8_roundtrip_and_parseval(x_huge, f_adv) == 0);
    }

    /* 3. NTT8 mod 65537 division-free full uint32_t reduction & strict Parseval */
    {
        const uint32_t unred[8] = {65537U, 65538U, 131074U, UINT32_MAX, 0U, 1U, 2U, 3U};
        uint32_t freq[8];
        assert(rosetta_mod65537_reduce(65537U) == 0U);
        assert(rosetta_mod65537_reduce(UINT32_MAX) == 0U);
        assert(rosetta_mod65537_mul(65538U, 65539U) == 2U);
        rosetta_ntt8_65537_forward(unred, freq);
        assert(rosetta_ntt8_65537_verify_parseval(unred, freq) == 0);
    }

    /* 4. Boundary ring: spoofed L01 drain & >5-bit residue refused with KILL */
    {
        rosetta_boundary_ring_t bank;
        const int32_t res_ok[3] = {0, 0, 0};
        const int32_t res_oob[3] = {16, 0, 0};
        rosetta_boundary_ring_init(&bank);
        assert(rosetta_boundary_ring_step(
            &bank, 1U, 1U, 1U, 0U, 0U, 0U, 0x5249534F525F4C31ULL, 1ULL, 1U, 0U, res_ok
        ) == VERDICT_OPEN);
        /* Spoofed drain with l01_seal = 1ULL must blow monotone fuse */
        assert(rosetta_boundary_ring_step(
            &bank, 0U, 1U, 1U, 0U, 1U, 0U, 1ULL, 2ULL, 1U, 0U, res_ok
        ) == VERDICT_KILL);
        assert(bank.monotone_or_fuse == 1U && bank.used_slots == 1U);

        rosetta_boundary_ring_init(&bank);
        assert(rosetta_boundary_ring_step(
            &bank, 1U, 1U, 1U, 0U, 0U, 0U, 0x5249534F525F4C31ULL, 1ULL, 1U, 0U, res_oob
        ) == VERDICT_KILL);
        assert(bank.monotone_or_fuse == 1U && bank.used_slots == 0U);
    }

    /* 5. Non-tautological 32-bit return-bus rev_ok & WAL trailing-pipe tamper */
    {
        rosetta_omni_state_t st;
        rosetta_omni_frame_t fr;
        rosetta_omni_result_t res;
        const char *bad_wal = "/tmp/rosetta_bad_seq_pipe.wal";
        FILE *fp;
        uint64_t cnt = 0ULL;

        rosetta_omni_state_init(&st);
        st.stage = (uint8_t)STAGE_VIABILITY;
        st.x[0] = 50;
        memset(&fr, 0, sizeof(fr));
        fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
        fr.target_stage = (uint8_t)STAGE_COMMITTED;
        fr.claimed_domain = (uint8_t)DOM_D1_REVERSIBLE;
        fr.witness_ready = 1U;
        fr.cand_count = 1U;
        fr.risk_max = 100U;
        fr.uncertainty_max = 100U;
        fr.symbol_id_l1 = 7U;
        fr.symbol_id_l2 = 7U;
        fr.object_digest_l1 = 0x1234ULL;
        fr.object_digest_l2 = 0x1234ULL;
        fr.digest_symbol = 0x1234ULL;
        fr.digest_control = 0x1234ULL;
        fr.digest_silicon = 0x1234ULL;
        fr.digest_witness = 0x1234ULL;
        fr.digest_ui = 0x1234ULL;
        fr.cycle_now = 10ULL;
        fr.cycle_horizon = 100ULL;
        fr.l01_responsibility_seal = 0xBEEFULL;
        fr.source_vec[0] = 100;
        fr.mirror_vec[1] = 100;
        fr.b_bound = 100;
        fr.energy_max = 300ULL;
        fr.care_c = 5;
        /* Cancellation spoof: 50 + 2147483640 - 2147483640 == 50 in 64b, wraps 32b bus! */
        fr.xi[0] = 2147483640;
        fr.u_cand[0][0] = -2147483640;
        fr.reported_y[0][0] = 50;
        rosetta_omni_step(&st, &fr, &res);
        assert(res.survivor_mask == 0U && res.verdict == VERDICT_HOLD);

        /* NULL safety */
        rosetta_omni_step(NULL, &fr, &res);
        assert(res.verdict == VERDICT_KILL && res.rail_mv == 0U);

        /* Malformed WAL "seq=1XYZ..." must fail closed */
        fp = fopen(bad_wal, "w");
        assert(fp != NULL);
        fputs(
            "seq=1XYZ|prev=0000000000000000000000000000000000000000000000000000000000000000"
            "|hash=0000000000000000000000000000000000000000000000000000000000000000\n",
            fp
        );
        fclose(fp);
        assert(rosetta_wal_verify_file(bad_wal, &cnt) != 0);
        (void)unlink(bad_wal);
    }
}

int main(void) {
    test_sha256_known_vector();
    test_pi_care_geometry();
    test_moreau_deadzone_symmetry();
    test_wal_append_and_tamper_detection();
    test_adversarial_hardening_regressions();
    printf("[C11_PASS] 5/5 ISO C11 unit, adversarial hardening, & SHA-256 fsync WAL suites verified.\n");
    return 0;
}
