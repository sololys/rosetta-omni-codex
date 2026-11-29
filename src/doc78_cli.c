/*
 * Rosetta-OMNI-Codex v1.2 — Document 78 Cyclic Voltammetry & Fault CLI Runner
 * ===========================================================================
 */

#include "doc78_tnd_sluice.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static void emit_step(
    const char *tag,
    doc78_sluice_state_t *st,
    const doc78_step_in_t *in
) {
    doc78_step_out_t out;
    doc78_sluice_step(st, in, &out);
    printf(
        "DOC78VEC tag=%s cyc=%" PRIu64 " state=0x%02x en=%u pol=%d dt=%u kill=%u kcnt=%" PRIu64 " s1p=0x%016" PRIx64 " s1m=0x%016" PRIx64 "\n",
        tag,
        out.cycle_coord,
        (unsigned)out.gate_state,
        (unsigned)out.actuate_enable,
        (int)out.active_polarity,
        (unsigned)out.deadtime_rem,
        (unsigned)out.kill_latched,
        out.kill_event_count,
        out.s1_plus_x,
        out.s1_minus_x
    );
}

int main(void) {
    doc78_sluice_state_t st;
    doc78_step_in_t in;

    doc78_sluice_init(&st, DOC78_DEFAULT_SALT, DOC78_VALID_WITNESS, 8ULL, 4U);

    memset(&in, 0, sizeof(in));
    in.s0.plus.x       = 0x1111ULL;
    in.s0.plus.theta   = 0x2222ULL;
    in.s0.plus.k_rule  = 0x9999ULL;
    in.s0.plus.m_mem   = 0x3333ULL;
    in.s0.minus.x      = 0x4444ULL;
    in.s0.minus.theta  = 0x5555ULL;
    in.s0.minus.k_rule = 0x9999ULL;
    in.s0.minus.m_mem  = 0x6666ULL;
    in.w_ext_token     = DOC78_VALID_WITNESS;

    /* 01: Anodic +U OPEN (arms deadtime_rem = 4) */
    in.s0.plus.sigma  = 1;
    in.s0.minus.sigma = -1;
    emit_step("CV01_ANODIC_OPEN", &st, &in);

    /* 02: Step to galvanic equilibrium 0 (dt: 4 -> 3) */
    in.s0.plus.sigma  = 0;
    in.s0.minus.sigma = 0;
    emit_step("CV02_DEADTIME_1", &st, &in);

    /* 03: Premature cathodic -U attempt after only 1 deadtime cycle -> HELD at 0 V (dt: 3 -> 2)! */
    in.s0.plus.sigma  = -1;
    in.s0.minus.sigma = 1;
    emit_step("CV03_EARLY_CATH_BLOCKED", &st, &in);

    /* 04..05: Finish deadtime countdown (dt: 2 -> 1 -> 0) */
    in.s0.plus.sigma  = 0;
    in.s0.minus.sigma = 0;
    emit_step("CV04_DEADTIME_3", &st, &in);
    emit_step("CV05_DEADTIME_4_DONE", &st, &in);

    /* 06: Cathodic -U without W_ext -> stays in HOLD (zero deadlock!) */
    in.s0.plus.sigma  = -1;
    in.s0.minus.sigma = 1;
    in.w_ext_token    = 0ULL;
    emit_step("CV06_CATH_NO_WITNESS_HOLD", &st, &in);

    /* 07: Cathodic -U with W_ext after full 4-cycle deadtime -> OPEN (-1) */
    in.w_ext_token = DOC78_VALID_WITNESS;
    emit_step("CV07_CATHODIC_OPEN", &st, &in);

    /* 08: Direct shoot-through (-1 -> +1 without 0) -> sticky KILL (0x00) */
    in.s0.plus.sigma  = 1;
    in.s0.minus.sigma = -1;
    emit_step("CV08_SHOOT_THROUGH_KILL", &st, &in);

    /* 09: Clean equilibrium input CANNOT self-resurrect from sticky KILL */
    in.s0.plus.sigma  = 0;
    in.s0.minus.sigma = 0;
    emit_step("CV09_STICKY_KILL_HOLDS", &st, &in);

    /* 10: Explicit Level-01 reset at sigma == 0 -> calm HOLD (kcnt=1 preserved, cyc=0) */
    in.l01_reset_stb   = 1U;
    in.l01_reset_token = DOC78_L01_RESET_TOKEN;
    emit_step("CV10_L01_RECOVER_HOLD", &st, &in);
    in.l01_reset_stb   = 0U;
    in.l01_reset_token = 0ULL;

    /* 11: Two's-complement poison sigma = -2 (2'sb10) -> sticky KILL */
    in.s0.plus.sigma  = -2;
    in.s0.minus.sigma = 0;
    emit_step("CV11_POISON_MINUS2_KILL", &st, &in);

    /* 12: L01 reset -> 13: 1-bit return-bus m_mem corruption -> sticky KILL */
    in.s0.plus.sigma  = 0;
    in.s0.minus.sigma = 0;
    in.l01_reset_stb   = 1U;
    in.l01_reset_token = DOC78_L01_RESET_TOKEN;
    emit_step("CV12_L01_RECOVER_2", &st, &in);
    in.l01_reset_stb     = 0U;
    in.l01_reset_token   = 0ULL;
    in.s0.plus.sigma     = 1;
    in.s0.minus.sigma    = -1;
    in.bus_fault_plus_m  = 1ULL;
    emit_step("CV13_MEM_1BIT_TAMPER_KILL", &st, &in);
    in.bus_fault_plus_m  = 0ULL;

    /* 14: L01 reset -> 15..24: Run clean anodic steps past max_cycle_budget=8 -> SAFE_STOP (0x3C) */
    in.s0.plus.sigma   = 0;
    in.s0.minus.sigma  = 0;
    in.l01_reset_stb   = 1U;
    in.l01_reset_token = DOC78_L01_RESET_TOKEN;
    emit_step("CV14_L01_RECOVER_3", &st, &in);
    in.l01_reset_stb   = 0U;
    in.l01_reset_token = 0ULL;

    /* 4 deadtime cycles after L01 reset before anodic OPEN */
    emit_step("CV15_POST_RST_DT1", &st, &in);
    emit_step("CV16_POST_RST_DT2", &st, &in);
    emit_step("CV17_POST_RST_DT3", &st, &in);
    emit_step("CV18_POST_RST_DT4", &st, &in);

    in.s0.plus.sigma  = 1;
    in.s0.minus.sigma = -1;
    emit_step("CV19_ANODIC_BEFORE_BUDGET", &st, &in);
    emit_step("CV20_BUDGET_5", &st, &in);
    emit_step("CV21_BUDGET_6", &st, &in);
    emit_step("CV22_BUDGET_7", &st, &in);
    emit_step("CV23_BUDGET_8_LAST_OPEN", &st, &in);
    emit_step("CV24_BUDGET_EXCEEDED_SAFE_STOP", &st, &in);

    return 0;
}
