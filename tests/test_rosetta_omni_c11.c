/*
 * Standalone ISO C11 Unit & SHA-256 fsync WAL Test Suite
 * ======================================================
 */

#include "rosetta_omni_codex.h"
#include "sha256_ledger.h"

#include <assert.h>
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

int main(void) {
    test_sha256_known_vector();
    test_pi_care_geometry();
    test_moreau_deadzone_symmetry();
    test_wal_append_and_tamper_detection();
    printf("[C11_PASS] 4/4 ISO C11 unit & SHA-256 fsync WAL suites verified.\n");
    return 0;
}
