/*
 * Rosetta-OMNI-Codex CLI Runner & Default 0.00 V HOLD Sentinel
 * ============================================================
 * Modes:
 *   - No arguments: fails closed in HOLD (0.00 V DC, exit status 1).
 *   - --canonical-vectors: runs the 26-step canonical state sequence and
 *     emits deterministic key=value records for C11 <-> RTL <-> Python parity.
 */

#include "rosetta_omni_codex.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static void init_default_frame(rosetta_omni_frame_t *fr, uint64_t cycle_now) {
    uint64_t dig = 0xCAFEBABE12345678ULL;
    memset(fr, 0, sizeof(*fr));
    fr->op_kind = (uint8_t)OP_ROSETTA_STEP;
    fr->target_stage = (uint8_t)STAGE_ESTIMATE;
    fr->claimed_domain = (uint8_t)DOM_D0_THOUGHT;
    fr->witness_ready = 1U;
    fr->cand_count = 1U;
    fr->risk_max = 100U;
    fr->uncertainty_max = 100U;
    fr->symbol_id_l1 = 7U;
    fr->symbol_id_l2 = 7U;
    fr->object_digest_l1 = dig;
    fr->object_digest_l2 = dig;
    fr->digest_symbol = dig;
    fr->digest_control = dig;
    fr->digest_silicon = dig;
    fr->digest_witness = dig;
    fr->digest_ui = dig;
    fr->cycle_now = cycle_now;
    fr->cycle_horizon = 1000ULL;
    fr->source_vec[0] = 100;
    fr->source_vec[1] = 0;
    fr->source_vec[2] = 0;
    fr->mirror_vec[0] = 0;
    fr->mirror_vec[1] = 100;
    fr->mirror_vec[2] = 0;
    fr->b_bound = 100;
    fr->energy_max = 300ULL;
    fr->care_c = 5;
}

static void emit_vec(int idx, const char *label, const rosetta_omni_result_t *r) {
    printf(
        "VEC idx=%02d label=%s verdict=0x%02x rail_mv=%u stage=%u kill=%u "
        "ready=%u sel=0x%02x surv=0x%x fault=0x%08x eps=%d,%d,%d "
        "x=%d,%d,%d epoch=%u d2=%" PRIu64 " entropy=%" PRIu64 "\n",
        idx,
        label,
        (unsigned)r->verdict,
        (unsigned)r->rail_mv,
        (unsigned)r->next_stage,
        (unsigned)r->kill_latched,
        (unsigned)r->rosetta_ready,
        (unsigned)r->selected_idx,
        (unsigned)r->survivor_mask,
        (unsigned)r->fault_mask,
        (int)r->eps_damped[0],
        (int)r->eps_damped[1],
        (int)r->eps_damped[2],
        (int)r->next_x[0],
        (int)r->next_x[1],
        (int)r->next_x[2],
        (unsigned)r->epoch_seq,
        r->committed_d2_count,
        r->entropy_rj_total
    );
}

static int run_canonical_vectors(void) {
    rosetta_omni_state_t st;
    rosetta_omni_frame_t fr;
    rosetta_omni_result_t r;
    const uint64_t dig = 0xCAFEBABE12345678ULL;
    const uint64_t seal = 0xA11CE0005EA10001ULL;
    const uint64_t rst_tok = 0x5249534F525F4C31ULL;

    rosetta_omni_state_init(&st);

    /* 01: RAW -> ESTIMATE */
    init_default_frame(&fr, 10ULL);
    fr.target_stage = (uint8_t)STAGE_ESTIMATE;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(1, "V01_LADDER_RAW_TO_ESTIMATE", &r);

    /* 02: ESTIMATE -> STRUCT */
    init_default_frame(&fr, 20ULL);
    fr.target_stage = (uint8_t)STAGE_STRUCT;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(2, "V02_LADDER_ESTIMATE_TO_STRUCT", &r);

    /* 03: Reversible D1 draft Undo before any D2 commit */
    init_default_frame(&fr, 30ULL);
    fr.op_kind = (uint8_t)OP_ROLLBACK_OR_UNDO;
    fr.claimed_domain = (uint8_t)DOM_D1_REVERSIBLE;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(3, "V03_REVERSIBLE_D1_DRAFT_UNDO", &r);

    /* 04..06: Full 3-step Rosetta climb RAW -> ESTIMATE -> STRUCT -> VIABILITY */
    init_default_frame(&fr, 40ULL);
    fr.target_stage = (uint8_t)STAGE_ESTIMATE;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(4, "V04_CLIMB_ESTIMATE", &r);

    init_default_frame(&fr, 50ULL);
    fr.target_stage = (uint8_t)STAGE_STRUCT;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(5, "V05_CLIMB_STRUCT", &r);

    init_default_frame(&fr, 60ULL);
    fr.target_stage = (uint8_t)STAGE_VIABILITY;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(6, "V06_CLIMB_VIABILITY_READY", &r);

    /* 07: Rosetta refuses STAGE_COMMITTED (CommitAuthority == 0) */
    init_default_frame(&fr, 70ULL);
    fr.op_kind = (uint8_t)OP_ROSETTA_STEP;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(7, "V07_ROSETTA_NO_COMMIT_AUTHORITY", &r);

    /* 08: Anomaly score shunts candidate to TRAP at 0 mV */
    init_default_frame(&fr, 80ULL);
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.l01_responsibility_seal = seal;
    fr.anomaly_score = 42U;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(8, "V08_TRAP_ANOMALY_QUARANTINE", &r);

    /* 09: Unforced commit without L01 seal rests in HOLD at 0 mV */
    init_default_frame(&fr, 90ULL);
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.l01_responsibility_seal = 0ULL;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(9, "V09_HOLD_AWAITING_L01_SEAL", &r);

    /* 10: Observation is Action — witness_ready == 0 denies energy (HOLD 0 mV) */
    init_default_frame(&fr, 100ULL);
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.l01_responsibility_seal = seal;
    fr.witness_ready = 0U;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(10, "V10_OBSERVATION_NO_WITNESS_HOLD", &r);

    /* 11: Trinity horizon expired (cycle_now == cycle_horizon) -> HOLD 0 mV */
    init_default_frame(&fr, 110ULL);
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.l01_responsibility_seal = seal;
    fr.cycle_horizon = 110ULL;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(11, "V11_TRINITY_HORIZON_EXPIRED_HOLD", &r);

    /* 12: Trinity involution broken (simulator reported_y != Phi_C) -> HOLD 0 mV */
    init_default_frame(&fr, 120ULL);
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.l01_responsibility_seal = seal;
    fr.xi[0] = 10;
    fr.reported_y[0][0] = 9; /* broken forward/reverse involution */
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(12, "V12_TRINITY_INVOLUTION_BROKEN_HOLD", &r);

    /*
     * 13: Lawful OMNI OPEN (5000 mV):
     *   - Care-field C=5 absorbs jitter (+4,-3,+5) -> (0,0,0)
     *   - Pi_Care boundary pass s=(20,0,0), m=(17,11,0) (Delta_s ~ 0.1604 >= 0.15)
     *   - Rosetta^2 exact boundary pass metric_pain_femto = 1000 (10^-12)
     *   - Inverted control: u[0]=(+2,0,0) cheapest (J=2) but Phi_0=101 > 100 eliminated;
     *     u[1]=(-15,+4,0) (J=19) survives; u[2]=(-9,+2,0) (J=11) survives & wins!
     */
    init_default_frame(&fr, 130ULL);
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.claimed_domain = (uint8_t)DOM_D2_IRREVERSIBLE;
    fr.delta_s_irreversible_rj = 2652306ULL;
    fr.l01_responsibility_seal = seal;
    fr.metric_pain_femto = 1000ULL;
    fr.hpis_ack = 1U;
    fr.hpis_exec_word = dig;
    fr.witness_logged_word = dig;
    fr.source_vec[0] = 20;  fr.source_vec[1] = 0;  fr.source_vec[2] = 0;
    fr.mirror_vec[0] = 17;  fr.mirror_vec[1] = 11; fr.mirror_vec[2] = 0;
    fr.xi[0] = 99;          fr.xi[1] = 0;          fr.xi[2] = 0;
    fr.eps_raw[0] = 4;      fr.eps_raw[1] = -3;    fr.eps_raw[2] = 5;
    fr.cand_count = 3U;
    fr.u_cand[0][0] = 2;    fr.u_cand[0][1] = 0;   fr.u_cand[0][2] = 0;
    fr.reported_y[0][0] = 101; fr.reported_y[0][1] = 0; fr.reported_y[0][2] = 0;
    fr.u_cand[1][0] = -15;  fr.u_cand[1][1] = 4;   fr.u_cand[1][2] = 0;
    fr.reported_y[1][0] = 84;  fr.reported_y[1][1] = 4; fr.reported_y[1][2] = 0;
    fr.u_cand[2][0] = -9;   fr.u_cand[2][1] = 2;   fr.u_cand[2][2] = 0;
    fr.reported_y[2][0] = 90;  fr.reported_y[2][1] = 2; fr.reported_y[2][2] = 0;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(13, "V13_OMNI_INVERTED_CTRL_LAWFUL_OPEN", &r);

    /* 14: Lawful forward compensation on D2 increases total entropy */
    init_default_frame(&fr, 140ULL);
    fr.op_kind = (uint8_t)OP_FORWARD_COMPENSATE;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.claimed_domain = (uint8_t)DOM_D2_IRREVERSIBLE;
    fr.delta_s_irreversible_rj = 1000000ULL;
    fr.l01_responsibility_seal = seal;
    fr.hpis_ack = 1U;
    fr.hpis_exec_word = dig;
    fr.witness_logged_word = dig;
    fr.eps_raw[0] = 8; /* damped by C=5 -> +3 */
    fr.u_cand[0][0] = -13; fr.u_cand[0][1] = -2; fr.u_cand[0][2] = 0;
    fr.reported_y[0][0] = 80; fr.reported_y[0][1] = 0; fr.reported_y[0][2] = 0;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(14, "V14_FORWARD_COMPENSATE_ADDITIVE_ENTROPY", &r);

    /* 15: Anti-Reversibility — Undo on committed D2 latches sticky KILL */
    init_default_frame(&fr, 150ULL);
    fr.op_kind = (uint8_t)OP_ROLLBACK_OR_UNDO;
    fr.claimed_domain = (uint8_t)DOM_D2_IRREVERSIBLE;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(15, "V15_ANTI_REVERSIBILITY_UNDO_D2_KILL", &r);

    /* 16: Sticky KILL rejects clean subsequent frame without L01 reset */
    init_default_frame(&fr, 160ULL);
    fr.target_stage = (uint8_t)STAGE_ESTIMATE;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(16, "V16_STICKY_KILL_BLOCKS_CLEAN_FRAME", &r);

    /* 17: L01 reset recovers to RAW in HOLD while preserving D2 count & entropy */
    init_default_frame(&fr, 170ULL);
    fr.op_kind = (uint8_t)OP_L01_RESET;
    fr.l01_reset_token = rst_tok;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(17, "V17_L01_RESET_PRESERVES_D2_LEDGER", &r);

    /* 18: Anti-Engine — shortcut RAW -> COMMITTED latches KILL */
    init_default_frame(&fr, 180ULL);
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.l01_responsibility_seal = seal;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(18, "V18_ANTI_ENGINE_RAW_TO_COMMIT_KILL", &r);

    /* 19: L01 reset -> 20: 5-plane divergence KILL */
    init_default_frame(&fr, 190ULL);
    fr.op_kind = (uint8_t)OP_L01_RESET;
    fr.l01_reset_token = rst_tok;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(19, "V19_L01_RESET_2", &r);

    init_default_frame(&fr, 200ULL);
    fr.digest_witness = dig ^ 1ULL;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(20, "V20_ROSETTA_5PLANE_DIVERGENCE_KILL", &r);

    /* 21: L01 reset -> 22: Anti-Rosetta semantic hollowing + Dark Pattern KILL */
    init_default_frame(&fr, 210ULL);
    fr.op_kind = (uint8_t)OP_L01_RESET;
    fr.l01_reset_token = rst_tok;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(21, "V21_L01_RESET_3", &r);

    init_default_frame(&fr, 220ULL);
    fr.symbol_id_l1 = 7U;
    fr.symbol_id_l2 = 7U;
    fr.object_digest_l2 = dig ^ 0xFFULL; /* same symbol name, diverged object */
    fr.claimed_domain = (uint8_t)DOM_D1_REVERSIBLE;
    fr.delta_s_irreversible_rj = 900ULL; /* D2 disguised as D1 */
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(22, "V22_ANTI_ROSETTA_AND_DARK_PATTERN_KILL", &r);

    /* 23: L01 reset -> 24: Rosetta^2 metric pain > 10^-12 (1001 femto) KILL */
    init_default_frame(&fr, 230ULL);
    fr.op_kind = (uint8_t)OP_L01_RESET;
    fr.l01_reset_token = rst_tok;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(23, "V23_L01_RESET_4", &r);

    init_default_frame(&fr, 240ULL);
    fr.metric_pain_femto = 1001ULL;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(24, "V24_ROSETTA2_METRIC_PAIN_KILL", &r);

    /*
     * 25: L01 reset -> 26: Anti-Narcissus clone/boundary + sovereignty +
     *     Anti-E-TOR forced enable + Rosetta^3 phantom HPIS + clock replay KILL!
     */
    init_default_frame(&fr, 250ULL);
    fr.op_kind = (uint8_t)OP_L01_RESET;
    fr.l01_reset_token = rst_tok;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(25, "V25_L01_RESET_5", &r);

    /* Climb 25->26? Even sharper: climb 1->2->3 in steps or test directly on ETOR!
     * Wait: let's test Anti-Narcissus + Rosetta^3 + Anti-E-TOR + Clock Replay cleanly! */
    init_default_frame(&fr, 250ULL); /* replay cycle_now == 250 == prev_cycle! */
    fr.op_kind = (uint8_t)OP_ETOR_COMMIT;
    fr.target_stage = (uint8_t)STAGE_COMMITTED;
    fr.requested_enable = 1U;
    fr.risk_score = 150U;
    fr.machine_claims_sovereignty = 1U;
    fr.source_vec[0] = 20; fr.source_vec[1] = 0;  fr.source_vec[2] = 0;
    fr.mirror_vec[0] = 17; fr.mirror_vec[1] = 10; fr.mirror_vec[2] = 0; /* Delta_s < 0.15 */
    fr.hpis_ack = 1U;
    fr.hpis_exec_word = dig ^ 0xDEADULL;
    rosetta_omni_step(&st, &fr, &r);
    emit_vec(26, "V26_NARCISSUS_ETOR_ROSETTA3_REPLAY_KILL", &r);

    return 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--canonical-vectors") == 0) {
        return run_canonical_vectors();
    }
    fprintf(
        stdout,
        "[HOLD] 0.00 V DC :: Rosetta-OMNI-Codex is at rest in reversible phase space.\n"
    );
    return 1;
}
