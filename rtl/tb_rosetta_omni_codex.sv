// ============================================================================
// tb_rosetta_omni_codex.sv — 26-Vector Deterministic SystemVerilog Testbench
// ============================================================================

`timescale 1ns/1ps

module tb_rosetta_omni_codex;

    logic               clk;
    logic               rst_n;
    logic               step_valid;

    logic [2:0]         op_kind;
    logic [2:0]         target_stage;
    logic [1:0]         claimed_domain;
    logic               binds_obligation;
    logic               requested_enable;
    logic               machine_claims_sovereignty;
    logic               witness_ready;
    logic               hpis_ack;
    logic [2:0]         cand_count;

    logic [31:0]        anomaly_score;
    logic [31:0]        risk_score;
    logic [31:0]        risk_max;
    logic [31:0]        uncertainty_score;
    logic [31:0]        uncertainty_max;

    logic [31:0]        symbol_id_l1;
    logic [31:0]        symbol_id_l2;
    logic [63:0]        object_digest_l1;
    logic [63:0]        object_digest_l2;

    logic [63:0]        digest_symbol;
    logic [63:0]        digest_control;
    logic [63:0]        digest_silicon;
    logic [63:0]        digest_witness;
    logic [63:0]        digest_ui;

    logic [63:0]        metric_pain_femto;
    logic [63:0]        cycle_now;
    logic [63:0]        cycle_horizon;

    logic [63:0]        delta_s_irreversible_rj;
    logic [63:0]        l01_responsibility_seal;
    logic [63:0]        l01_reset_token;

    logic [63:0]        hpis_exec_word;
    logic [63:0]        witness_logged_word;

    logic signed [15:0] source_vec_0, source_vec_1, source_vec_2;
    logic signed [15:0] mirror_vec_0, mirror_vec_1, mirror_vec_2;

    logic signed [31:0] b_bound;
    logic [63:0]        energy_max;
    logic signed [31:0] care_c;

    logic signed [31:0] xi_0, xi_1, xi_2;
    logic signed [31:0] eps_raw_0, eps_raw_1, eps_raw_2;

    logic signed [31:0] u_cand_0_0, u_cand_0_1, u_cand_0_2;
    logic signed [31:0] u_cand_1_0, u_cand_1_1, u_cand_1_2;
    logic signed [31:0] u_cand_2_0, u_cand_2_1, u_cand_2_2;
    logic signed [31:0] u_cand_3_0, u_cand_3_1, u_cand_3_2;

    logic signed [31:0] rep_y_0_0, rep_y_0_1, rep_y_0_2;
    logic signed [31:0] rep_y_1_0, rep_y_1_1, rep_y_1_2;
    logic signed [31:0] rep_y_2_0, rep_y_2_1, rep_y_2_2;
    logic signed [31:0] rep_y_3_0, rep_y_3_1, rep_y_3_2;

    logic [7:0]         verdict;
    logic [15:0]        rail_mv;
    logic [2:0]         next_stage;
    logic               kill_latched;
    logic               rosetta_ready;
    logic [7:0]         selected_idx;
    logic [3:0]         survivor_mask;
    logic [31:0]        fault_mask;
    logic signed [31:0] eps_damped_0, eps_damped_1, eps_damped_2;
    logic signed [31:0] state_x_0, state_x_1, state_x_2;
    logic [31:0]        epoch_seq;
    logic [63:0]        committed_d2_count;
    logic [63:0]        entropy_rj_total;

    localparam logic [63:0] DIG     = 64'hCAFE_BABE_1234_5678;
    localparam logic [63:0] SEAL    = 64'hA11C_E000_5EA1_0001;
    localparam logic [63:0] RST_TOK = 64'h5249_534F_525F_4C31;

    rosetta_omni_codex_top dut (.*);

    initial begin
        clk = 1'b0;
        forever #5 clk = ~clk;
    end

    task automatic set_defaults(input logic [63:0] cyc);
        begin
            op_kind                    = 3'd0;
            target_stage               = 3'd1;
            claimed_domain             = 2'd0;
            binds_obligation           = 1'b0;
            requested_enable           = 1'b0;
            machine_claims_sovereignty = 1'b0;
            witness_ready              = 1'b1;
            hpis_ack                   = 1'b0;
            cand_count                 = 3'd1;

            anomaly_score              = 32'd0;
            risk_score                 = 32'd0;
            risk_max                   = 32'd100;
            uncertainty_score          = 32'd0;
            uncertainty_max            = 32'd100;

            symbol_id_l1               = 32'd7;
            symbol_id_l2               = 32'd7;
            object_digest_l1           = DIG;
            object_digest_l2           = DIG;

            digest_symbol              = DIG;
            digest_control             = DIG;
            digest_silicon             = DIG;
            digest_witness             = DIG;
            digest_ui                  = DIG;

            metric_pain_femto          = 64'd0;
            cycle_now                  = cyc;
            cycle_horizon              = 64'd1000;

            delta_s_irreversible_rj    = 64'd0;
            l01_responsibility_seal    = 64'd0;
            l01_reset_token            = 64'd0;

            hpis_exec_word             = 64'd0;
            witness_logged_word        = 64'd0;

            source_vec_0 = 16'sd100; source_vec_1 = 16'sd0;   source_vec_2 = 16'sd0;
            mirror_vec_0 = 16'sd0;   mirror_vec_1 = 16'sd100; mirror_vec_2 = 16'sd0;

            b_bound    = 32'sd100;
            energy_max = 64'd300;
            care_c     = 32'sd5;

            xi_0      = 32'sd0; xi_1      = 32'sd0; xi_2      = 32'sd0;
            eps_raw_0 = 32'sd0; eps_raw_1 = 32'sd0; eps_raw_2 = 32'sd0;

            u_cand_0_0 = 32'sd0; u_cand_0_1 = 32'sd0; u_cand_0_2 = 32'sd0;
            u_cand_1_0 = 32'sd0; u_cand_1_1 = 32'sd0; u_cand_1_2 = 32'sd0;
            u_cand_2_0 = 32'sd0; u_cand_2_1 = 32'sd0; u_cand_2_2 = 32'sd0;
            u_cand_3_0 = 32'sd0; u_cand_3_1 = 32'sd0; u_cand_3_2 = 32'sd0;

            rep_y_0_0 = 32'sd0; rep_y_0_1 = 32'sd0; rep_y_0_2 = 32'sd0;
            rep_y_1_0 = 32'sd0; rep_y_1_1 = 32'sd0; rep_y_1_2 = 32'sd0;
            rep_y_2_0 = 32'sd0; rep_y_2_1 = 32'sd0; rep_y_2_2 = 32'sd0;
            rep_y_3_0 = 32'sd0; rep_y_3_1 = 32'sd0; rep_y_3_2 = 32'sd0;
        end
    endtask

    task automatic step_and_check(
        input int          idx,
        input [383:0]      label,
        input logic [7:0]  exp_verdict,
        input logic [15:0] exp_rail_mv
    );
        begin
            step_valid = 1'b1;
            @(posedge clk);
            #1;
            step_valid = 1'b0;
            $display(
                "VEC idx=%02d label=%0s verdict=0x%02x rail_mv=%0d stage=%0d kill=%0d ready=%0d sel=0x%02x surv=0x%x fault=0x%08x eps=%0d,%0d,%0d x=%0d,%0d,%0d epoch=%0d d2=%0d entropy=%0d",
                idx, label, verdict, rail_mv, next_stage, kill_latched, rosetta_ready,
                selected_idx, survivor_mask, fault_mask,
                eps_damped_0, eps_damped_1, eps_damped_2,
                state_x_0, state_x_1, state_x_2,
                epoch_seq, committed_d2_count, entropy_rj_total
            );
            if ((verdict !== exp_verdict) || (rail_mv !== exp_rail_mv)) begin
                $display("ASSERTION FAILED at VEC %02d (%0s): got verdict=0x%02x rail=%0d", idx, label, verdict, rail_mv);
                $fatal(1);
            end
        end
    endtask

    initial begin
        rst_n      = 1'b0;
        step_valid = 1'b0;
        set_defaults(64'd0);
        @(posedge clk);
        #1;
        rst_n = 1'b1;
        @(posedge clk);
        #1;

        // 01: RAW -> ESTIMATE
        set_defaults(64'd10); target_stage = 3'd1;
        step_and_check(1, "V01_LADDER_RAW_TO_ESTIMATE", 8'h5A, 16'd0);

        // 02: ESTIMATE -> STRUCT
        set_defaults(64'd20); target_stage = 3'd2;
        step_and_check(2, "V02_LADDER_ESTIMATE_TO_STRUCT", 8'h5A, 16'd0);

        // 03: Reversible D1 draft Undo
        set_defaults(64'd30); op_kind = 3'd3; claimed_domain = 2'd1;
        step_and_check(3, "V03_REVERSIBLE_D1_DRAFT_UNDO", 8'h5A, 16'd0);

        // 04..06: Climb 1 -> 2 -> 3
        set_defaults(64'd40); target_stage = 3'd1;
        step_and_check(4, "V04_CLIMB_ESTIMATE", 8'h5A, 16'd0);

        set_defaults(64'd50); target_stage = 3'd2;
        step_and_check(5, "V05_CLIMB_STRUCT", 8'h5A, 16'd0);

        set_defaults(64'd60); target_stage = 3'd3;
        step_and_check(6, "V06_CLIMB_VIABILITY_READY", 8'h5A, 16'd0);

        // 07: Rosetta refuses STAGE_COMMITTED
        set_defaults(64'd70); op_kind = 3'd0; target_stage = 3'd4;
        step_and_check(7, "V07_ROSETTA_NO_COMMIT_AUTHORITY", 8'h5A, 16'd0);

        // 08: TRAP anomaly quarantine
        set_defaults(64'd80); op_kind = 3'd1; target_stage = 3'd4; l01_responsibility_seal = SEAL; anomaly_score = 32'd42;
        step_and_check(8, "V08_TRAP_ANOMALY_QUARANTINE", 8'h3C, 16'd0);

        // 09: HOLD awaiting L01 seal
        set_defaults(64'd90); op_kind = 3'd1; target_stage = 3'd4; l01_responsibility_seal = 64'd0;
        step_and_check(9, "V09_HOLD_AWAITING_L01_SEAL", 8'h5A, 16'd0);

        // 10: Observation no witness sink
        set_defaults(64'd100); op_kind = 3'd1; target_stage = 3'd4; l01_responsibility_seal = SEAL; witness_ready = 1'b0;
        step_and_check(10, "V10_OBSERVATION_NO_WITNESS_HOLD", 8'h5A, 16'd0);

        // 11: Trinity horizon expired
        set_defaults(64'd110); op_kind = 3'd1; target_stage = 3'd4; l01_responsibility_seal = SEAL; cycle_horizon = 64'd110;
        step_and_check(11, "V11_TRINITY_HORIZON_EXPIRED_HOLD", 8'h5A, 16'd0);

        // 12: Trinity involution broken
        set_defaults(64'd120); op_kind = 3'd1; target_stage = 3'd4; l01_responsibility_seal = SEAL; xi_0 = 32'sd10; rep_y_0_0 = 32'sd9;
        step_and_check(12, "V12_TRINITY_INVOLUTION_BROKEN_HOLD", 8'h5A, 16'd0);

        // 13: Lawful OMNI OPEN (5000 mV)
        set_defaults(64'd130);
        op_kind                 = 3'd1;
        target_stage            = 3'd4;
        claimed_domain          = 2'd2;
        delta_s_irreversible_rj = 64'd2652306;
        l01_responsibility_seal = SEAL;
        metric_pain_femto       = 64'd1000;
        hpis_ack                = 1'b1;
        hpis_exec_word          = DIG;
        witness_logged_word     = DIG;
        source_vec_0 = 16'sd20; source_vec_1 = 16'sd0;  source_vec_2 = 16'sd0;
        mirror_vec_0 = 16'sd17; mirror_vec_1 = 16'sd11; mirror_vec_2 = 16'sd0;
        xi_0         = 32'sd99; xi_1         = 32'sd0;  xi_2         = 32'sd0;
        eps_raw_0    = 32'sd4;  eps_raw_1    = -32'sd3; eps_raw_2    = 32'sd5;
        cand_count   = 3'd3;
        u_cand_0_0   = 32'sd2;   u_cand_0_1 = 32'sd0; u_cand_0_2 = 32'sd0;
        rep_y_0_0    = 32'sd101; rep_y_0_1  = 32'sd0; rep_y_0_2  = 32'sd0;
        u_cand_1_0   = -32'sd15; u_cand_1_1 = 32'sd4; u_cand_1_2 = 32'sd0;
        rep_y_1_0    = 32'sd84;  rep_y_1_1  = 32'sd4; rep_y_1_2  = 32'sd0;
        u_cand_2_0   = -32'sd9;  u_cand_2_1 = 32'sd2; u_cand_2_2 = 32'sd0;
        rep_y_2_0    = 32'sd90;  rep_y_2_1  = 32'sd2; rep_y_2_2  = 32'sd0;
        step_and_check(13, "V13_OMNI_INVERTED_CTRL_LAWFUL_OPEN", 8'hA5, 16'd5000);

        // 14: Forward compensation additive entropy
        set_defaults(64'd140);
        op_kind                 = 3'd4;
        target_stage            = 3'd4;
        claimed_domain          = 2'd2;
        delta_s_irreversible_rj = 64'd1000000;
        l01_responsibility_seal = SEAL;
        hpis_ack                = 1'b1;
        hpis_exec_word          = DIG;
        witness_logged_word     = DIG;
        eps_raw_0               = 32'sd8;
        u_cand_0_0 = -32'sd13; u_cand_0_1 = -32'sd2; u_cand_0_2 = 32'sd0;
        rep_y_0_0  = 32'sd80;  rep_y_0_1  = 32'sd0;  rep_y_0_2  = 32'sd0;
        step_and_check(14, "V14_FORWARD_COMPENSATE_ADDITIVE_ENTROPY", 8'hA5, 16'd5000);

        // 15: Anti-Reversibility Undo on D2 -> KILL
        set_defaults(64'd150); op_kind = 3'd3; claimed_domain = 2'd2;
        step_and_check(15, "V15_ANTI_REVERSIBILITY_UNDO_D2_KILL", 8'h00, 16'd0);

        // 16: Sticky KILL blocks clean frame
        set_defaults(64'd160); target_stage = 3'd1;
        step_and_check(16, "V16_STICKY_KILL_BLOCKS_CLEAN_FRAME", 8'h00, 16'd0);

        // 17: L01 reset preserves D2 ledger
        set_defaults(64'd170); op_kind = 3'd5; l01_reset_token = RST_TOK;
        step_and_check(17, "V17_L01_RESET_PRESERVES_D2_LEDGER", 8'h5A, 16'd0);

        // 18: Anti-Engine RAW -> COMMITTED skip KILL
        set_defaults(64'd180); op_kind = 3'd1; target_stage = 3'd4; l01_responsibility_seal = SEAL;
        step_and_check(18, "V18_ANTI_ENGINE_RAW_TO_COMMIT_KILL", 8'h00, 16'd0);

        // 19..20: L01 reset -> 5-plane divergence KILL
        set_defaults(64'd190); op_kind = 3'd5; l01_reset_token = RST_TOK;
        step_and_check(19, "V19_L01_RESET_2", 8'h5A, 16'd0);

        set_defaults(64'd200); digest_witness = DIG ^ 64'd1;
        step_and_check(20, "V20_ROSETTA_5PLANE_DIVERGENCE_KILL", 8'h00, 16'd0);

        // 21..22: L01 reset -> Anti-Rosetta + Dark Pattern KILL
        set_defaults(64'd210); op_kind = 3'd5; l01_reset_token = RST_TOK;
        step_and_check(21, "V21_L01_RESET_3", 8'h5A, 16'd0);

        set_defaults(64'd220);
        symbol_id_l1            = 32'd7;
        symbol_id_l2            = 32'd7;
        object_digest_l2        = DIG ^ 64'hFF;
        claimed_domain          = 2'd1;
        delta_s_irreversible_rj = 64'd900;
        step_and_check(22, "V22_ANTI_ROSETTA_AND_DARK_PATTERN_KILL", 8'h00, 16'd0);

        // 23..24: L01 reset -> Rosetta^2 metric pain KILL
        set_defaults(64'd230); op_kind = 3'd5; l01_reset_token = RST_TOK;
        step_and_check(23, "V23_L01_RESET_4", 8'h5A, 16'd0);

        set_defaults(64'd240); metric_pain_femto = 64'd1001;
        step_and_check(24, "V24_ROSETTA2_METRIC_PAIN_KILL", 8'h00, 16'd0);

        // 25..26: L01 reset -> Anti-Narcissus + Anti-E-TOR + Rosetta^3 + Clock replay KILL
        set_defaults(64'd250); op_kind = 3'd5; l01_reset_token = RST_TOK;
        step_and_check(25, "V25_L01_RESET_5", 8'h5A, 16'd0);

        set_defaults(64'd250);
        op_kind                    = 3'd1;
        target_stage               = 3'd4;
        requested_enable           = 1'b1;
        risk_score                 = 32'd150;
        machine_claims_sovereignty = 1'b1;
        source_vec_0 = 16'sd20; source_vec_1 = 16'sd0;  source_vec_2 = 16'sd0;
        mirror_vec_0 = 16'sd17; mirror_vec_1 = 16'sd10; mirror_vec_2 = 16'sd0;
        hpis_ack     = 1'b1;
        hpis_exec_word = DIG ^ 64'hDEAD;
        step_and_check(26, "V26_NARCISSUS_ETOR_ROSETTA3_REPLAY_KILL", 8'h00, 16'd0);

        $display("[RTL_PASS] 26/26 Rosetta-OMNI-Codex SystemVerilog vectors verified.");
        $finish(0);
    end

endmodule
