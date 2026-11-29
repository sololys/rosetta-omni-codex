// ============================================================================
// tb_doc78_sluice.sv — 24-Step Cyclic Voltammetry & Adversarial RTL Testbench
// ============================================================================
// Simulates (+U -> 0 -> premature -U blocked -> 4-cycle deadtime -> -U OPEN ->
// shoot-through KILL -> sticky KILL hold -> L01 recovery -> 2'sb10 (-2) poison
// KILL -> 1-bit m_mem tamper KILL -> MAX_CYCLE_BUDGET SAFE_STOP) in XOR == 0
// lockstep with C11 (doc78_cli.c) and Python (engines/doc78_tnd_sluice.py).
// ============================================================================

`timescale 1ns/1ps

module tb_doc78_sluice;

    logic               clk;
    logic               rst_n;
    logic               step_en;
    logic               l01_reset_stb;
    logic [63:0]        l01_reset_token;

    logic [63:0]        s0_plus_x, s0_plus_theta, s0_plus_k, s0_plus_m;
    logic signed [1:0]  s0_plus_sigma;
    logic [63:0]        s0_minus_x, s0_minus_theta, s0_minus_k, s0_minus_m;
    logic signed [1:0]  s0_minus_sigma;

    logic [63:0]        w_ext_token;
    logic [63:0]        bus_fault_plus_m;
    logic [63:0]        bus_fault_k;

    logic [63:0]        cycle_coord;
    logic [63:0]        s1_plus_x;
    logic [63:0]        s1_minus_x;
    logic [7:0]         gate_state;
    logic               actuate_enable;
    logic signed [1:0]  active_polarity;
    logic [7:0]         deadtime_rem;
    logic               kill_latched;
    logic [63:0]        kill_event_count;

    localparam logic [63:0] WITNESS = 64'hCAFE_BABE_1337_D00D;
    localparam logic [63:0] L01_TOK = 64'h5249_534F_525F_4C31;

    doc78_tnd_sluice #(
        .PROTOCOL_SALT    (64'h243F_6A88_85A3_08D3),
        .VALID_WITNESS    (WITNESS),
        .MAX_CYCLE_BUDGET (64'd8),
        .DEADTIME_CYCLES  (8'd4)
    ) dut (.*);

    initial begin
        clk = 1'b0;
        forever #5 clk = ~clk;
    end

    task automatic pulse_and_check(
        input [319:0]      tag,
        input logic [7:0]  exp_state,
        input logic        exp_en,
        input signed [1:0] exp_pol
    );
        begin
            step_en = 1'b1;
            @(posedge clk);
            #1;
            step_en = 1'b0;
            $display(
                "DOC78VEC tag=%0s cyc=%0d state=0x%02x en=%0d pol=%0d dt=%0d kill=%0d kcnt=%0d s1p=0x%016x s1m=0x%016x",
                tag, cycle_coord, gate_state, actuate_enable, active_polarity,
                deadtime_rem, kill_latched, kill_event_count, s1_plus_x, s1_minus_x
            );
            if ((gate_state !== exp_state) || (actuate_enable !== exp_en) || (active_polarity !== exp_pol)) begin
                $display("ASSERT FAILED at %0s: got state=0x%02x en=%0d pol=%0d",
                         tag, gate_state, actuate_enable, active_polarity);
                $fatal(1);
            end
        end
    endtask

    initial begin
        rst_n            = 1'b0;
        step_en          = 1'b0;
        l01_reset_stb    = 1'b0;
        l01_reset_token  = 64'd0;
        s0_plus_x        = 64'h1111;
        s0_plus_theta    = 64'h2222;
        s0_plus_k        = 64'h9999;
        s0_plus_m        = 64'h3333;
        s0_plus_sigma    = 2'sd0;
        s0_minus_x       = 64'h4444;
        s0_minus_theta   = 64'h5555;
        s0_minus_k       = 64'h9999;
        s0_minus_m       = 64'h6666;
        s0_minus_sigma   = 2'sd0;
        w_ext_token      = WITNESS;
        bus_fault_plus_m = 64'd0;
        bus_fault_k      = 64'd0;

        @(posedge clk); #1;
        rst_n = 1'b1;
        @(posedge clk); #1;

        // 01: Anodic +U OPEN
        s0_plus_sigma = 2'sd1; s0_minus_sigma = -2'sd1;
        pulse_and_check("CV01_ANODIC_OPEN", 8'hA5, 1'b1, 2'sd1);

        // 02: Galvanic equilibrium 0 (deadtime 4 -> 3)
        s0_plus_sigma = 2'sd0; s0_minus_sigma = 2'sd0;
        pulse_and_check("CV02_DEADTIME_1", 8'h5A, 1'b0, 2'sd0);

        // 03: Premature cathodic -U blocked in HOLD at 0 V (deadtime 3 -> 2)
        s0_plus_sigma = -2'sd1; s0_minus_sigma = 2'sd1;
        pulse_and_check("CV03_EARLY_CATH_BLOCKED", 8'h5A, 1'b0, 2'sd0);

        // 04..05: Finish deadtime countdown (2 -> 1 -> 0)
        s0_plus_sigma = 2'sd0; s0_minus_sigma = 2'sd0;
        pulse_and_check("CV04_DEADTIME_3", 8'h5A, 1'b0, 2'sd0);
        pulse_and_check("CV05_DEADTIME_4_DONE", 8'h5A, 1'b0, 2'sd0);

        // 06: Cathodic -U without W_ext -> HOLD (no deadlock!)
        s0_plus_sigma = -2'sd1; s0_minus_sigma = 2'sd1; w_ext_token = 64'd0;
        pulse_and_check("CV06_CATH_NO_WITNESS_HOLD", 8'h5A, 1'b0, 2'sd0);

        // 07: Cathodic -U with W_ext -> OPEN (-1)
        w_ext_token = WITNESS;
        pulse_and_check("CV07_CATHODIC_OPEN", 8'hA5, 1'b1, -2'sd1);

        // 08: Direct shoot-through (-1 -> +1) -> sticky KILL (0x00)
        s0_plus_sigma = 2'sd1; s0_minus_sigma = -2'sd1;
        pulse_and_check("CV08_SHOOT_THROUGH_KILL", 8'h00, 1'b0, 2'sd0);

        // 09: Clean equilibrium cannot self-resurrect from sticky KILL
        s0_plus_sigma = 2'sd0; s0_minus_sigma = 2'sd0;
        pulse_and_check("CV09_STICKY_KILL_HOLDS", 8'h00, 1'b0, 2'sd0);

        // 10: Explicit Level-01 reset -> calm HOLD
        l01_reset_stb = 1'b1; l01_reset_token = L01_TOK;
        pulse_and_check("CV10_L01_RECOVER_HOLD", 8'h5A, 1'b0, 2'sd0);
        l01_reset_stb = 1'b0; l01_reset_token = 64'd0;

        // 11: Two's-complement poison 2'sb10 (-2) -> sticky KILL
        s0_plus_sigma = 2'sb10; s0_minus_sigma = 2'sd0;
        pulse_and_check("CV11_POISON_MINUS2_KILL", 8'h00, 1'b0, 2'sd0);

        // 12..13: L01 reset -> 1-bit m_mem tamper -> sticky KILL
        s0_plus_sigma = 2'sd0; s0_minus_sigma = 2'sd0;
        l01_reset_stb = 1'b1; l01_reset_token = L01_TOK;
        pulse_and_check("CV12_L01_RECOVER_2", 8'h5A, 1'b0, 2'sd0);
        l01_reset_stb = 1'b0; l01_reset_token = 64'd0;

        s0_plus_sigma = 2'sd1; s0_minus_sigma = -2'sd1; bus_fault_plus_m = 64'd1;
        pulse_and_check("CV13_MEM_1BIT_TAMPER_KILL", 8'h00, 1'b0, 2'sd0);
        bus_fault_plus_m = 64'd0;

        // 14..24: L01 reset -> 4 deadtime cycles -> anodic OPEN -> SAFE_STOP (0x3C) past budget=8
        s0_plus_sigma = 2'sd0; s0_minus_sigma = 2'sd0;
        l01_reset_stb = 1'b1; l01_reset_token = L01_TOK;
        pulse_and_check("CV14_L01_RECOVER_3", 8'h5A, 1'b0, 2'sd0);
        l01_reset_stb = 1'b0; l01_reset_token = 64'd0;

        pulse_and_check("CV15_POST_RST_DT1", 8'h5A, 1'b0, 2'sd0);
        pulse_and_check("CV16_POST_RST_DT2", 8'h5A, 1'b0, 2'sd0);
        pulse_and_check("CV17_POST_RST_DT3", 8'h5A, 1'b0, 2'sd0);
        pulse_and_check("CV18_POST_RST_DT4", 8'h5A, 1'b0, 2'sd0);

        s0_plus_sigma = 2'sd1; s0_minus_sigma = -2'sd1;
        pulse_and_check("CV19_ANODIC_BEFORE_BUDGET", 8'hA5, 1'b1, 2'sd1);
        pulse_and_check("CV20_BUDGET_5", 8'hA5, 1'b1, 2'sd1);
        pulse_and_check("CV21_BUDGET_6", 8'hA5, 1'b1, 2'sd1);
        pulse_and_check("CV22_BUDGET_7", 8'hA5, 1'b1, 2'sd1);
        pulse_and_check("CV23_BUDGET_8_LAST_OPEN", 8'hA5, 1'b1, 2'sd1);
        pulse_and_check("CV24_BUDGET_EXCEEDED_SAFE_STOP", 8'h3C, 1'b0, 2'sd0);

        $display("[DOC78_RTL_PASS] 24/24 Document 78 cyclic voltammetry & fault vectors verified.");
        $finish(0);
    end

endmodule
