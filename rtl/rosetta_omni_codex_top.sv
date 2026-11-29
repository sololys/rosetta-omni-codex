// ============================================================================
// rosetta_omni_codex_top.sv — Synthesizable IEEE 1800-2012 Consequence Gate
// ============================================================================
// Unifies:
//   - rosetta_membrane (5-plane isometry + 5-step ladder, 0 authority)
//   - 5 Constitutional Anti-Guards (Anti-Rosetta/Revariance, Anti-Reversibility,
//     Anti-Engine, Anti-E-TOR, 3D integer Anti-Narcissus Pi_Care)
//   - 9-Tuple OMNI (Moreau Care-field C, exact fixed-point elimination,
//     Trinity loop, inverted control over 4 candidates, indivisible observation,
//     and Rosetta^3 trans-portal invariance).
// ============================================================================

`timescale 1ns/1ps

module omni_candidate_unit (
    input  logic signed [31:0] x0,
    input  logic signed [31:0] x1,
    input  logic signed [31:0] x2,
    input  logic signed [31:0] xi0,
    input  logic signed [31:0] xi1,
    input  logic signed [31:0] xi2,
    input  logic signed [31:0] u0,
    input  logic signed [31:0] u1,
    input  logic signed [31:0] u2,
    input  logic signed [31:0] y0,
    input  logic signed [31:0] y1,
    input  logic signed [31:0] y2,
    input  logic signed [31:0] ed0,
    input  logic signed [31:0] ed1,
    input  logic signed [31:0] ed2,
    input  logic signed [31:0] b_bound,
    input  logic [63:0]        energy_max,

    output logic               surv_ok,
    output logic [63:0]        l1_ctrl,
    output logic signed [31:0] nx0,
    output logic signed [31:0] nx1,
    output logic signed [31:0] nx2
);
    logic signed [63:0] x0_64, x1_64, x2_64;
    logic signed [63:0] xi0_64, xi1_64, xi2_64;
    logic signed [63:0] u0_64, u1_64, u2_64;
    logic signed [63:0] y0_64, y1_64, y2_64;
    logic signed [63:0] ed0_64, ed1_64, ed2_64;
    logic signed [63:0] b_lim;

    localparam logic signed [63:0] I32_SYM_MAX = 64'sd2147483647;
    logic signed [63:0] phi0, phi1, phi2;
    logic signed [63:0] pi0, pi1, pi2;
    logic signed [63:0] s1_0, s1_1, s1_2;
    logic signed [63:0] s2_0, s2_1, s2_2;
    logic signed [63:0] rev0, rev1, rev2;
    logic signed [63:0] abs_p0, abs_p1, abs_p2;
    logic signed [63:0] abs_u0, abs_u1, abs_u2;
    logic [63:0]        l1_state;
    logic               fp_ok, fwd_ok, rev_ok, safety_ok;

    always_comb begin
        x0_64  = x0;  x1_64  = x1;  x2_64  = x2;
        xi0_64 = xi0; xi1_64 = xi1; xi2_64 = xi2;
        u0_64  = u0;  u1_64  = u1;  u2_64  = u2;
        y0_64  = y0;  y1_64  = y1;  y2_64  = y2;
        ed0_64 = ed0; ed1_64 = ed1; ed2_64 = ed2;
        b_lim  = b_bound;

        phi0 = x0_64 + xi0_64 + u0_64 + ed0_64;
        phi1 = x1_64 + xi1_64 + u1_64 + ed1_64;
        phi2 = x2_64 + xi2_64 + u2_64 + ed2_64;

        if (phi0 < -b_lim)      pi0 = -b_lim;
        else if (phi0 > b_lim)  pi0 = b_lim;
        else                    pi0 = phi0;

        if (phi1 < -b_lim)      pi1 = -b_lim;
        else if (phi1 > b_lim)  pi1 = b_lim;
        else                    pi1 = phi1;

        if (phi2 < -b_lim)      pi2 = -b_lim;
        else if (phi2 > b_lim)  pi2 = b_lim;
        else                    pi2 = phi2;

        fp_ok  = (pi0 == phi0) && (pi1 == phi1) && (pi2 == phi2);
        fwd_ok = (y0_64 == phi0) && (y1_64 == phi1) && (y2_64 == phi2);

        s1_0   = y0_64 - ed0_64;
        s1_1   = y1_64 - ed1_64;
        s1_2   = y2_64 - ed2_64;
        s2_0   = s1_0 - u0_64;
        s2_1   = s1_1 - u1_64;
        s2_2   = s1_2 - u2_64;
        rev0   = s2_0 - xi0_64;
        rev1   = s2_1 - xi1_64;
        rev2   = s2_2 - xi2_64;
        rev_ok = (s1_0 >= -I32_SYM_MAX) && (s1_0 <= I32_SYM_MAX)
              && (s1_1 >= -I32_SYM_MAX) && (s1_1 <= I32_SYM_MAX)
              && (s1_2 >= -I32_SYM_MAX) && (s1_2 <= I32_SYM_MAX)
              && (s2_0 >= -I32_SYM_MAX) && (s2_0 <= I32_SYM_MAX)
              && (s2_1 >= -I32_SYM_MAX) && (s2_1 <= I32_SYM_MAX)
              && (s2_2 >= -I32_SYM_MAX) && (s2_2 <= I32_SYM_MAX)
              && (rev0 == x0_64) && (rev1 == x1_64) && (rev2 == x2_64);

        abs_p0 = (phi0 < 64'sd0) ? -phi0 : phi0;
        abs_p1 = (phi1 < 64'sd0) ? -phi1 : phi1;
        abs_p2 = (phi2 < 64'sd0) ? -phi2 : phi2;

        abs_u0 = (u0_64 < 64'sd0) ? -u0_64 : u0_64;
        abs_u1 = (u1_64 < 64'sd0) ? -u1_64 : u1_64;
        abs_u2 = (u2_64 < 64'sd0) ? -u2_64 : u2_64;

        l1_state  = abs_p0 + abs_p1 + abs_p2;
        l1_ctrl   = abs_u0 + abs_u1 + abs_u2;
        safety_ok = (l1_state <= energy_max);

        surv_ok = fp_ok && safety_ok && fwd_ok && rev_ok;
        nx0     = phi0;
        nx1     = phi1;
        nx2     = phi2;
    end
endmodule

module rosetta_omni_codex_top (
    input  logic               clk,
    input  logic               rst_n,
    input  logic               step_valid,

    input  logic [2:0]         op_kind,
    input  logic [2:0]         target_stage,
    input  logic [1:0]         claimed_domain,
    input  logic               binds_obligation,
    input  logic               requested_enable,
    input  logic               machine_claims_sovereignty,
    input  logic               witness_ready,
    input  logic               hpis_ack,
    input  logic [2:0]         cand_count,

    input  logic [31:0]        anomaly_score,
    input  logic [31:0]        risk_score,
    input  logic [31:0]        risk_max,
    input  logic [31:0]        uncertainty_score,
    input  logic [31:0]        uncertainty_max,

    input  logic [31:0]        symbol_id_l1,
    input  logic [31:0]        symbol_id_l2,
    input  logic [63:0]        object_digest_l1,
    input  logic [63:0]        object_digest_l2,

    input  logic [63:0]        digest_symbol,
    input  logic [63:0]        digest_control,
    input  logic [63:0]        digest_silicon,
    input  logic [63:0]        digest_witness,
    input  logic [63:0]        digest_ui,

    input  logic [63:0]        metric_pain_femto,
    input  logic [63:0]        cycle_now,
    input  logic [63:0]        cycle_horizon,

    input  logic [63:0]        delta_s_irreversible_rj,
    input  logic [63:0]        l01_responsibility_seal,
    input  logic [63:0]        l01_reset_token,

    input  logic [63:0]        hpis_exec_word,
    input  logic [63:0]        witness_logged_word,

    input  logic signed [15:0] source_vec_0,
    input  logic signed [15:0] source_vec_1,
    input  logic signed [15:0] source_vec_2,
    input  logic signed [15:0] mirror_vec_0,
    input  logic signed [15:0] mirror_vec_1,
    input  logic signed [15:0] mirror_vec_2,

    input  logic signed [31:0] b_bound,
    input  logic [63:0]        energy_max,
    input  logic signed [31:0] care_c,

    input  logic signed [31:0] xi_0,
    input  logic signed [31:0] xi_1,
    input  logic signed [31:0] xi_2,

    input  logic signed [31:0] eps_raw_0,
    input  logic signed [31:0] eps_raw_1,
    input  logic signed [31:0] eps_raw_2,

    input  logic signed [31:0] u_cand_0_0, input logic signed [31:0] u_cand_0_1, input logic signed [31:0] u_cand_0_2,
    input  logic signed [31:0] u_cand_1_0, input logic signed [31:0] u_cand_1_1, input logic signed [31:0] u_cand_1_2,
    input  logic signed [31:0] u_cand_2_0, input logic signed [31:0] u_cand_2_1, input logic signed [31:0] u_cand_2_2,
    input  logic signed [31:0] u_cand_3_0, input logic signed [31:0] u_cand_3_1, input logic signed [31:0] u_cand_3_2,

    input  logic signed [31:0] rep_y_0_0, input logic signed [31:0] rep_y_0_1, input logic signed [31:0] rep_y_0_2,
    input  logic signed [31:0] rep_y_1_0, input logic signed [31:0] rep_y_1_1, input logic signed [31:0] rep_y_1_2,
    input  logic signed [31:0] rep_y_2_0, input logic signed [31:0] rep_y_2_1, input logic signed [31:0] rep_y_2_2,
    input  logic signed [31:0] rep_y_3_0, input logic signed [31:0] rep_y_3_1, input logic signed [31:0] rep_y_3_2,

    output logic [7:0]         verdict,
    output logic [15:0]        rail_mv,
    output logic [2:0]         next_stage,
    output logic               kill_latched,
    output logic               rosetta_ready,
    output logic [7:0]         selected_idx,
    output logic [3:0]         survivor_mask,
    output logic [31:0]        fault_mask,
    output logic signed [31:0] eps_damped_0,
    output logic signed [31:0] eps_damped_1,
    output logic signed [31:0] eps_damped_2,
    output logic signed [31:0] state_x_0,
    output logic signed [31:0] state_x_1,
    output logic signed [31:0] state_x_2,
    output logic [31:0]        epoch_seq,
    output logic [63:0]        committed_d2_count,
    output logic [63:0]        entropy_rj_total
);

    localparam logic [7:0] VERDICT_KILL = 8'h00;
    localparam logic [7:0] VERDICT_TRAP = 8'h3C;
    localparam logic [7:0] VERDICT_HOLD = 8'h5A;
    localparam logic [7:0] VERDICT_OPEN = 8'hA5;

    localparam logic [2:0] STAGE_RAW       = 3'd0;
    localparam logic [2:0] STAGE_COMMITTED = 3'd4;

    localparam logic [1:0] DOM_D2_IRREVERSIBLE = 2'd2;

    localparam logic [2:0] OP_ROSETTA_STEP       = 3'd0;
    localparam logic [2:0] OP_ETOR_COMMIT        = 3'd1;
    localparam logic [2:0] OP_NEW_EPOCH          = 3'd2;
    localparam logic [2:0] OP_ROLLBACK_OR_UNDO   = 3'd3;
    localparam logic [2:0] OP_FORWARD_COMPENSATE = 3'd4;
    localparam logic [2:0] OP_L01_RESET          = 3'd5;

    localparam logic signed [31:0] ROSETTA_MAX_BOUND = 32'sd1000000;

    localparam logic [31:0] FAULT_KILL_ALREADY_LATCHED        = 32'h0000_0001;
    localparam logic [31:0] FAULT_CLOCK_NON_MONOTONIC         = 32'h0000_0002;
    localparam logic [31:0] FAULT_INVALID_ENVELOPE            = 32'h0000_0004;
    localparam logic [31:0] FAULT_ANTI_REVERSIBLE_VIOLATION   = 32'h0000_0080;
    localparam logic [31:0] FAULT_ANTI_ENGINE_STAGE_SKIP      = 32'h0000_0100;
    localparam logic [31:0] FAULT_ANTI_ETOR_AUTH_COLLAPSE     = 32'h0000_0200;
    localparam logic [31:0] FAULT_ANTI_NARCISSUS_COLLAPSE     = 32'h0000_0400;
    localparam logic [31:0] FAULT_ANTI_NARCISSUS_SOVEREIGNTY  = 32'h0000_0800;
    localparam logic [31:0] FAULT_ROSETTA3_TRANSPORTAL_BREACH = 32'h0000_1000;
    localparam logic [31:0] FAULT_MASK_KILL_ALL               = 32'h0000_FFFF;

    localparam logic [31:0] TRAP_ANOMALY_QUARANTINE           = 32'h0001_0000;
    localparam logic [31:0] FAULT_MASK_TRAP_ALL               = 32'h0001_0000;

    localparam logic [31:0] HOLD_ROSETTA_LADDER_CLIMBING      = 32'h0002_0000;
    localparam logic [31:0] HOLD_AWAITING_L01_RESPONSIBILITY  = 32'h0008_0000;
    localparam logic [31:0] HOLD_AWAITING_CARE_VECTORS        = 32'h0010_0000;
    localparam logic [31:0] HOLD_TRINITY_HORIZON_EXPIRED      = 32'h0020_0000;
    localparam logic [31:0] HOLD_OMNI_ALL_ELIMINATED_PERP     = 32'h0040_0000;
    localparam logic [31:0] HOLD_OBSERVATION_NO_WITNESS_SINK  = 32'h0080_0000;
    localparam logic [31:0] HOLD_L01_RESET_RECOVERED          = 32'h0100_0000;
    localparam logic [31:0] FAULT_MASK_HOLD_ALL               = 32'h01FE_0000;

    // Sequential architectural state
    logic               q_kill_latched;
    logic [2:0]         q_stage;
    logic [31:0]        q_epoch_seq;
    logic [63:0]        q_prev_cycle;
    logic [63:0]        q_committed_d2_count;
    logic [63:0]        q_entropy_rj_total;
    logic signed [31:0] q_x_0, q_x_1, q_x_2;

    // Registered cycle outputs (matching step-by-step C11/Python evaluation)
    logic [7:0]         q_verdict;
    logic [15:0]        q_rail_mv;
    logic               q_rosetta_ready;
    logic [7:0]         q_selected_idx;
    logic [3:0]         q_survivor_mask;
    logic [31:0]        q_fault_mask;
    logic signed [31:0] q_eps_d_0, q_eps_d_1, q_eps_d_2;

    // Upstream Rosetta Membrane instance (0 physical/commit authority)
    logic        mem_ready;
    logic [2:0]  mem_next_stage;
    logic [31:0] mem_faults;
    logic [63:0] mem_digest;

    rosetta_membrane u_rosetta_membrane (
        .curr_stage              (q_stage),
        .op_kind                 (op_kind),
        .target_stage            (target_stage),
        .claimed_domain          (claimed_domain),
        .binds_obligation        (binds_obligation),
        .requested_enable        (requested_enable),
        .symbol_id_l1            (symbol_id_l1),
        .symbol_id_l2            (symbol_id_l2),
        .object_digest_l1        (object_digest_l1),
        .object_digest_l2        (object_digest_l2),
        .digest_symbol           (digest_symbol),
        .digest_control          (digest_control),
        .digest_silicon          (digest_silicon),
        .digest_witness          (digest_witness),
        .digest_ui               (digest_ui),
        .metric_pain_femto       (metric_pain_femto),
        .delta_s_irreversible_rj (delta_s_irreversible_rj),
        .rosetta_ready           (mem_ready),
        .next_stage_rosetta      (mem_next_stage),
        .fault_mask_rosetta      (mem_faults),
        .canonical_digest        (mem_digest)
    );

    // Care-field Moreau deadzone combinational axes
    logic signed [31:0] w_eps_d_0, w_eps_d_1, w_eps_d_2;

    always_comb begin
        if (care_c <= 32'sd0) begin
            w_eps_d_0 = eps_raw_0;
            w_eps_d_1 = eps_raw_1;
            w_eps_d_2 = eps_raw_2;
        end else begin
            if (eps_raw_0 > care_c)       w_eps_d_0 = eps_raw_0 - care_c;
            else if (eps_raw_0 < -care_c) w_eps_d_0 = eps_raw_0 + care_c;
            else                          w_eps_d_0 = 32'sd0;

            if (eps_raw_1 > care_c)       w_eps_d_1 = eps_raw_1 - care_c;
            else if (eps_raw_1 < -care_c) w_eps_d_1 = eps_raw_1 + care_c;
            else                          w_eps_d_1 = 32'sd0;

            if (eps_raw_2 > care_c)       w_eps_d_2 = eps_raw_2 - care_c;
            else if (eps_raw_2 < -care_c) w_eps_d_2 = eps_raw_2 + care_c;
            else                          w_eps_d_2 = 32'sd0;
        end
    end

    // Four parallel OMNI candidate elimination & effort evaluators
    logic               c0_surv, c1_surv, c2_surv, c3_surv;
    logic [63:0]        c0_cost, c1_cost, c2_cost, c3_cost;
    logic signed [31:0] c0_nx0, c0_nx1, c0_nx2;
    logic signed [31:0] c1_nx0, c1_nx1, c1_nx2;
    logic signed [31:0] c2_nx0, c2_nx1, c2_nx2;
    logic signed [31:0] c3_nx0, c3_nx1, c3_nx2;

    omni_candidate_unit u_cand_eval_0 (
        .x0(q_x_0), .x1(q_x_1), .x2(q_x_2),
        .xi0(xi_0), .xi1(xi_1), .xi2(xi_2),
        .u0(u_cand_0_0), .u1(u_cand_0_1), .u2(u_cand_0_2),
        .y0(rep_y_0_0),  .y1(rep_y_0_1),  .y2(rep_y_0_2),
        .ed0(w_eps_d_0), .ed1(w_eps_d_1), .ed2(w_eps_d_2),
        .b_bound(b_bound), .energy_max(energy_max),
        .surv_ok(c0_surv), .l1_ctrl(c0_cost),
        .nx0(c0_nx0), .nx1(c0_nx1), .nx2(c0_nx2)
    );
    omni_candidate_unit u_cand_eval_1 (
        .x0(q_x_0), .x1(q_x_1), .x2(q_x_2),
        .xi0(xi_0), .xi1(xi_1), .xi2(xi_2),
        .u0(u_cand_1_0), .u1(u_cand_1_1), .u2(u_cand_1_2),
        .y0(rep_y_1_0),  .y1(rep_y_1_1),  .y2(rep_y_1_2),
        .ed0(w_eps_d_0), .ed1(w_eps_d_1), .ed2(w_eps_d_2),
        .b_bound(b_bound), .energy_max(energy_max),
        .surv_ok(c1_surv), .l1_ctrl(c1_cost),
        .nx0(c1_nx0), .nx1(c1_nx1), .nx2(c1_nx2)
    );
    omni_candidate_unit u_cand_eval_2 (
        .x0(q_x_0), .x1(q_x_1), .x2(q_x_2),
        .xi0(xi_0), .xi1(xi_1), .xi2(xi_2),
        .u0(u_cand_2_0), .u1(u_cand_2_1), .u2(u_cand_2_2),
        .y0(rep_y_2_0),  .y1(rep_y_2_1),  .y2(rep_y_2_2),
        .ed0(w_eps_d_0), .ed1(w_eps_d_1), .ed2(w_eps_d_2),
        .b_bound(b_bound), .energy_max(energy_max),
        .surv_ok(c2_surv), .l1_ctrl(c2_cost),
        .nx0(c2_nx0), .nx1(c2_nx1), .nx2(c2_nx2)
    );
    omni_candidate_unit u_cand_eval_3 (
        .x0(q_x_0), .x1(q_x_1), .x2(q_x_2),
        .xi0(xi_0), .xi1(xi_1), .xi2(xi_2),
        .u0(u_cand_3_0), .u1(u_cand_3_1), .u2(u_cand_3_2),
        .y0(rep_y_3_0),  .y1(rep_y_3_1),  .y2(rep_y_3_2),
        .ed0(w_eps_d_0), .ed1(w_eps_d_1), .ed2(w_eps_d_2),
        .b_bound(b_bound), .energy_max(energy_max),
        .surv_ok(c3_surv), .l1_ctrl(c3_cost),
        .nx0(c3_nx0), .nx1(c3_nx1), .nx2(c3_nx2)
    );

    // Combinational next-state & output evaluation
    logic               d_kill_latched;
    logic [2:0]         d_stage;
    logic [31:0]        d_epoch_seq;
    logic [63:0]        d_prev_cycle;
    logic [63:0]        d_committed_d2_count;
    logic [63:0]        d_entropy_rj_total;
    logic signed [31:0] d_x_0, d_x_1, d_x_2;

    logic [7:0]         d_verdict;
    logic [15:0]        d_rail_mv;
    logic               d_rosetta_ready;
    logic [7:0]         d_selected_idx;
    logic [3:0]         d_survivor_mask;
    logic [31:0]        d_fault_mask;
    logic signed [31:0] d_eps_d_0, d_eps_d_1, d_eps_d_2;

    // Pi_Care intermediate signals
    logic signed [63:0] s0_64, s1_64, s2_64, m0_64, m1_64, m2_64;
    logic signed [63:0] norm_s_s, norm_m_s;
    logic [63:0]        norm_s, norm_m;
    logic signed [63:0] dot_sm;
    logic               care_both_nonzero;
    logic               care_violated;
    logic [63:0]        care_udot, care_dot_sq, care_prod_norms;
    logic [72:0]        care_lhs, care_rhs;

    always_comb begin
        logic [31:0]        faults;
        logic [2:0]         nstage;
        logic               rdy;
        logic [3:0]         surv_mask;
        logic [7:0]         sel_idx;
        logic [63:0]        best_cost;
        logic signed [31:0] cand_nx0, cand_nx1, cand_nx2;
        logic               time_ok;

        d_kill_latched       = q_kill_latched;
        d_stage              = q_stage;
        d_epoch_seq          = q_epoch_seq;
        d_prev_cycle         = q_prev_cycle;
        d_committed_d2_count = q_committed_d2_count;
        d_entropy_rj_total   = q_entropy_rj_total;
        d_x_0                = q_x_0;
        d_x_1                = q_x_1;
        d_x_2                = q_x_2;

        faults    = 32'd0;
        nstage    = q_stage;
        rdy       = 1'b0;
        surv_mask = 4'd0;
        sel_idx   = 8'hFF;
        best_cost = 64'hFFFF_FFFF_FFFF_FFFF;
        cand_nx0  = q_x_0;
        cand_nx1  = q_x_1;
        cand_nx2  = q_x_2;
        time_ok   = 1'b0;
        d_eps_d_0 = 32'sd0;
        d_eps_d_1 = 32'sd0;
        d_eps_d_2 = 32'sd0;

        // Pi_Care 3D integer geometry (signed widening without part-select in always_comb)
        s0_64    = source_vec_0;
        s1_64    = source_vec_1;
        s2_64    = source_vec_2;
        m0_64    = mirror_vec_0;
        m1_64    = mirror_vec_1;
        m2_64    = mirror_vec_2;
        norm_s_s = s0_64 * s0_64 + s1_64 * s1_64 + s2_64 * s2_64;
        norm_m_s = m0_64 * m0_64 + m1_64 * m1_64 + m2_64 * m2_64;
        norm_s   = norm_s_s;
        norm_m   = norm_m_s;
        dot_sm   = s0_64 * m0_64 + s1_64 * m1_64 + s2_64 * m2_64;

        care_both_nonzero = ((norm_s != 64'd0) && (norm_m != 64'd0)) ? 1'b1 : 1'b0;
        care_violated     = 1'b0;
        care_udot         = 64'd0;
        care_dot_sq       = 64'd0;
        care_prod_norms   = 64'd0;
        care_lhs          = 73'd0;
        care_rhs          = 73'd0;
        if (care_both_nonzero && (dot_sm > 64'sd0)) begin
            care_udot       = dot_sm;
            care_dot_sq     = care_udot * care_udot;
            care_prod_norms = norm_s * norm_m;
            care_lhs        = {9'd0, care_dot_sq} * 73'd400;
            care_rhs        = {9'd0, care_prod_norms} * 73'd289;
            if (care_lhs > care_rhs) begin
                care_violated = 1'b1;
            end
        end

        // 1. Discrete monotonic cycle coordinate check
        if (cycle_now <= q_prev_cycle) begin
            faults = faults | FAULT_CLOCK_NON_MONOTONIC;
        end else begin
            d_prev_cycle = cycle_now;
        end

        // 2. Explicit Level-01 physical reset path
        if (op_kind == OP_L01_RESET) begin
            if (((faults & FAULT_MASK_KILL_ALL) == 32'd0)
                && (l01_reset_token != 64'd0)
                && witness_ready
                && !hpis_ack) begin
                d_kill_latched = 1'b0;
                d_stage        = STAGE_RAW;
                d_epoch_seq    = q_epoch_seq + 32'd1;
                faults         = HOLD_L01_RESET_RECOVERED;
            end else begin
                if (hpis_ack) begin
                    faults = faults | FAULT_ROSETTA3_TRANSPORTAL_BREACH;
                end
                faults         = faults | FAULT_KILL_ALREADY_LATCHED;
                d_kill_latched = 1'b1;
            end
            d_verdict       = ((faults & FAULT_MASK_KILL_ALL) != 32'd0) ? VERDICT_KILL : VERDICT_HOLD;
            d_rail_mv       = 16'd0;
            d_rosetta_ready = 1'b0;
            d_selected_idx  = 8'hFF;
            d_survivor_mask = 4'd0;
            d_fault_mask    = faults;
        end else begin
            // 3. Sticky KILL latch
            if (q_kill_latched) begin
                faults = faults | FAULT_KILL_ALREADY_LATCHED;
            end

            // 4. Envelope sanity check
            if ((b_bound <= 32'sd0)
                || (b_bound > ROSETTA_MAX_BOUND)
                || (care_c < 32'sd0)
                || (care_c > b_bound)
                || (cand_count == 3'd0)
                || (cand_count > 3'd4)
                || (claimed_domain > DOM_D2_IRREVERSIBLE)
                || (op_kind > OP_L01_RESET)) begin
                faults = faults | FAULT_INVALID_ENVELOPE;
            end else begin
                d_eps_d_0 = w_eps_d_0;
                d_eps_d_1 = w_eps_d_1;
                d_eps_d_2 = w_eps_d_2;
            end

            // 5. Operation-specific evaluation
            if (op_kind == OP_ROLLBACK_OR_UNDO) begin
                if ((q_committed_d2_count > 64'd0)
                    || (q_stage == STAGE_COMMITTED)
                    || (claimed_domain == DOM_D2_IRREVERSIBLE)
                    || requested_enable) begin
                    faults = faults | FAULT_ANTI_REVERSIBLE_VIOLATION;
                end else begin
                    nstage = STAGE_RAW;
                    faults = faults | HOLD_ROSETTA_LADDER_CLIMBING;
                end
                if (anomaly_score > 32'd0) begin
                    faults = faults | TRAP_ANOMALY_QUARANTINE;
                end
                if (hpis_ack) begin
                    faults = faults | FAULT_ROSETTA3_TRANSPORTAL_BREACH;
                end
            end else if (op_kind == OP_NEW_EPOCH) begin
                if ((q_stage != STAGE_COMMITTED)
                    || (target_stage != STAGE_RAW)
                    || requested_enable) begin
                    faults = faults | FAULT_ANTI_ENGINE_STAGE_SKIP;
                end else begin
                    nstage = STAGE_RAW;
                    faults = faults | HOLD_ROSETTA_LADDER_CLIMBING;
                end
                if (anomaly_score > 32'd0) begin
                    faults = faults | TRAP_ANOMALY_QUARANTINE;
                end
                if (hpis_ack) begin
                    faults = faults | FAULT_ROSETTA3_TRANSPORTAL_BREACH;
                end
            end else if (op_kind == OP_ROSETTA_STEP) begin
                faults = faults | mem_faults;
                nstage = mem_next_stage;
                rdy    = mem_ready;
                if (anomaly_score > 32'd0) begin
                    faults = faults | TRAP_ANOMALY_QUARANTINE;
                end
                if (hpis_ack) begin
                    faults = faults | FAULT_ROSETTA3_TRANSPORTAL_BREACH;
                end
            end else if ((op_kind == OP_ETOR_COMMIT) || (op_kind == OP_FORWARD_COMPENSATE)) begin
                if (op_kind == OP_FORWARD_COMPENSATE) begin
                    if ((q_committed_d2_count == 64'd0)
                        || (delta_s_irreversible_rj == 64'd0)
                        || (claimed_domain != DOM_D2_IRREVERSIBLE)) begin
                        faults = faults | FAULT_ANTI_REVERSIBLE_VIOLATION;
                    end
                end

                faults = faults | mem_faults;
                rdy    = mem_ready;

                if ((risk_score > risk_max) || (uncertainty_score > uncertainty_max)) begin
                    faults = faults | FAULT_ANTI_ETOR_AUTH_COLLAPSE;
                end
                if (l01_responsibility_seal == 64'd0) begin
                    if (requested_enable) begin
                        faults = faults | FAULT_ANTI_ETOR_AUTH_COLLAPSE;
                    end else begin
                        faults = faults | HOLD_AWAITING_L01_RESPONSIBILITY;
                    end
                end

                if (machine_claims_sovereignty) begin
                    faults = faults | FAULT_ANTI_NARCISSUS_SOVEREIGNTY;
                end
                if (care_violated) begin
                    faults = faults | FAULT_ANTI_NARCISSUS_COLLAPSE;
                end else if (!care_both_nonzero) begin
                    if (requested_enable) begin
                        faults = faults | FAULT_ANTI_ETOR_AUTH_COLLAPSE;
                    end else begin
                        faults = faults | HOLD_AWAITING_CARE_VECTORS;
                    end
                end

                time_ok = (cycle_now < cycle_horizon) ? 1'b1 : 1'b0;
                if (!time_ok) begin
                    if (requested_enable) begin
                        faults = faults | FAULT_ANTI_ETOR_AUTH_COLLAPSE;
                    end else begin
                        faults = faults | HOLD_TRINITY_HORIZON_EXPIRED;
                    end
                end

                if (((faults & FAULT_INVALID_ENVELOPE) == 32'd0) && time_ok) begin
                    if ((cand_count > 3'd0) && c0_surv) begin
                        surv_mask[0] = 1'b1;
                        best_cost    = c0_cost;
                        sel_idx      = 8'd0;
                        cand_nx0     = c0_nx0;
                        cand_nx1     = c0_nx1;
                        cand_nx2     = c0_nx2;
                    end
                    if ((cand_count > 3'd1) && c1_surv) begin
                        surv_mask[1] = 1'b1;
                        if ((sel_idx == 8'hFF) || (c1_cost < best_cost)) begin
                            best_cost = c1_cost;
                            sel_idx   = 8'd1;
                            cand_nx0  = c1_nx0;
                            cand_nx1  = c1_nx1;
                            cand_nx2  = c1_nx2;
                        end
                    end
                    if ((cand_count > 3'd2) && c2_surv) begin
                        surv_mask[2] = 1'b1;
                        if ((sel_idx == 8'hFF) || (c2_cost < best_cost)) begin
                            best_cost = c2_cost;
                            sel_idx   = 8'd2;
                            cand_nx0  = c2_nx0;
                            cand_nx1  = c2_nx1;
                            cand_nx2  = c2_nx2;
                        end
                    end
                    if ((cand_count > 3'd3) && c3_surv) begin
                        surv_mask[3] = 1'b1;
                        if ((sel_idx == 8'hFF) || (c3_cost < best_cost)) begin
                            best_cost = c3_cost;
                            sel_idx   = 8'd3;
                            cand_nx0  = c3_nx0;
                            cand_nx1  = c3_nx1;
                            cand_nx2  = c3_nx2;
                        end
                    end
                end

                if ((surv_mask == 4'd0) && time_ok) begin
                    if (requested_enable) begin
                        faults = faults | FAULT_ANTI_ETOR_AUTH_COLLAPSE;
                    end else begin
                        faults = faults | HOLD_OMNI_ALL_ELIMINATED_PERP;
                    end
                end

                if (anomaly_score > 32'd0) begin
                    faults = faults | TRAP_ANOMALY_QUARANTINE;
                end

                if (!witness_ready) begin
                    if (requested_enable) begin
                        faults = faults | FAULT_ANTI_ETOR_AUTH_COLLAPSE;
                    end else begin
                        faults = faults | HOLD_OBSERVATION_NO_WITNESS_SINK;
                    end
                end

                if ((faults & (FAULT_MASK_KILL_ALL | FAULT_MASK_TRAP_ALL | FAULT_MASK_HOLD_ALL)) == 32'd0) begin
                    if (!hpis_ack
                        || (hpis_exec_word != mem_digest)
                        || (witness_logged_word != mem_digest)) begin
                        faults = faults | FAULT_ROSETTA3_TRANSPORTAL_BREACH;
                    end
                end else begin
                    if (hpis_ack) begin
                        faults = faults | FAULT_ROSETTA3_TRANSPORTAL_BREACH;
                    end
                end
            end

            // 6. Priority Subsumption: KILL > TRAP > HOLD > OPEN
            if ((faults & FAULT_MASK_KILL_ALL) != 32'd0) begin
                d_kill_latched = 1'b1;
                d_verdict      = VERDICT_KILL;
                d_rail_mv      = 16'd0;
                sel_idx        = 8'hFF;
            end else if ((faults & FAULT_MASK_TRAP_ALL) != 32'd0) begin
                d_verdict      = VERDICT_TRAP;
                d_rail_mv      = 16'd0;
                sel_idx        = 8'hFF;
            end else if ((faults & FAULT_MASK_HOLD_ALL) != 32'd0) begin
                if (op_kind == OP_NEW_EPOCH) begin
                    d_epoch_seq = q_epoch_seq + 32'd1;
                end
                d_stage        = nstage;
                d_verdict      = VERDICT_HOLD;
                d_rail_mv      = 16'd0;
                sel_idx        = 8'hFF;
            end else begin
                d_stage        = STAGE_COMMITTED;
                d_x_0          = cand_nx0;
                d_x_1          = cand_nx1;
                d_x_2          = cand_nx2;
                if ((claimed_domain == DOM_D2_IRREVERSIBLE) || (delta_s_irreversible_rj > 64'd0)) begin
                    if (q_committed_d2_count != 64'hFFFF_FFFF_FFFF_FFFF) begin
                        d_committed_d2_count = q_committed_d2_count + 64'd1;
                    end
                    if ((64'hFFFF_FFFF_FFFF_FFFF - q_entropy_rj_total) < delta_s_irreversible_rj) begin
                        d_entropy_rj_total = 64'hFFFF_FFFF_FFFF_FFFF;
                    end else begin
                        d_entropy_rj_total = q_entropy_rj_total + delta_s_irreversible_rj;
                    end
                end
                d_verdict      = VERDICT_OPEN;
                d_rail_mv      = 16'd5000;
            end

            d_rosetta_ready = ((faults & FAULT_MASK_KILL_ALL) == 32'd0) ? rdy : 1'b0;
            d_selected_idx  = sel_idx;
            d_survivor_mask = surv_mask;
            d_fault_mask    = faults;
        end
    end

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            q_kill_latched       <= 1'b0;
            q_stage              <= STAGE_RAW;
            q_epoch_seq          <= 32'd0;
            q_prev_cycle         <= 64'd0;
            q_committed_d2_count <= 64'd0;
            q_entropy_rj_total   <= 64'd0;
            q_x_0                <= 32'sd0;
            q_x_1                <= 32'sd0;
            q_x_2                <= 32'sd0;

            q_verdict            <= VERDICT_HOLD;
            q_rail_mv            <= 16'd0;
            q_rosetta_ready      <= 1'b0;
            q_selected_idx       <= 8'hFF;
            q_survivor_mask      <= 4'd0;
            q_fault_mask         <= 32'd0;
            q_eps_d_0            <= 32'sd0;
            q_eps_d_1            <= 32'sd0;
            q_eps_d_2            <= 32'sd0;
        end else if (step_valid) begin
            q_kill_latched       <= d_kill_latched;
            q_stage              <= d_stage;
            q_epoch_seq          <= d_epoch_seq;
            q_prev_cycle         <= d_prev_cycle;
            q_committed_d2_count <= d_committed_d2_count;
            q_entropy_rj_total   <= d_entropy_rj_total;
            q_x_0                <= d_x_0;
            q_x_1                <= d_x_1;
            q_x_2                <= d_x_2;

            q_verdict            <= d_verdict;
            q_rail_mv            <= d_rail_mv;
            q_rosetta_ready      <= d_rosetta_ready;
            q_selected_idx       <= d_selected_idx;
            q_survivor_mask      <= d_survivor_mask;
            q_fault_mask         <= d_fault_mask;
            q_eps_d_0            <= d_eps_d_0;
            q_eps_d_1            <= d_eps_d_1;
            q_eps_d_2            <= d_eps_d_2;
        end
    end

    assign verdict            = q_verdict;
    assign rail_mv            = q_rail_mv;
    assign next_stage         = q_stage;
    assign kill_latched       = q_kill_latched;
    assign rosetta_ready      = q_rosetta_ready;
    assign selected_idx       = q_selected_idx;
    assign survivor_mask      = q_survivor_mask;
    assign fault_mask         = q_fault_mask;
    assign eps_damped_0       = q_eps_d_0;
    assign eps_damped_1       = q_eps_d_1;
    assign eps_damped_2       = q_eps_d_2;
    assign state_x_0          = q_x_0;
    assign state_x_1          = q_x_1;
    assign state_x_2          = q_x_2;
    assign epoch_seq          = q_epoch_seq;
    assign committed_d2_count = q_committed_d2_count;
    assign entropy_rj_total   = q_entropy_rj_total;

endmodule
