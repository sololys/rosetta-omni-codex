// ============================================================================
// rosetta_hw_primitives.sv — Synthesizable IEEE 1800-2012 Hardware Primitives
// ============================================================================
// Bit-exact SystemVerilog RTL twins (XOR == 0 with ISO C11 & Python) for:
//   1. moreau_split_recover_3d  — Exact orthogonal deadzone split & inverse
//   2. feistel64_return_sluice  — Palindromic 64-bit Feistel involution & bus XOR
//   3. clock_coordinate_guard   — Discrete cycle coordinate & settling guard
//   4. finite_boundary_ring64   — Non-erasing 64x256-bit ring bank (16,384 bits)
//   5. wht8_spectral_sluice     — Exact 64-bit 8-point Walsh-Hadamard sluice
//   6. ntt8_sluice_65537        — Division-free 8-point NTT / INTT mod 65537
// ============================================================================

`timescale 1ns/1ps

// ----------------------------------------------------------------------------
// 1. Exact Moreau Deadzone Split & Lossless Reconstruction (0 extra sign bits)
// ----------------------------------------------------------------------------
module moreau_split_recover_3d (
    input  logic signed [31:0] eps_raw_0,
    input  logic signed [31:0] eps_raw_1,
    input  logic signed [31:0] eps_raw_2,
    input  logic signed [31:0] care_c,
    input  logic signed [31:0] x_pre_0,
    input  logic signed [31:0] x_pre_1,
    input  logic signed [31:0] x_pre_2,
    input  logic signed [31:0] xi_0,
    input  logic signed [31:0] xi_1,
    input  logic signed [31:0] xi_2,
    input  logic signed [31:0] u_0,
    input  logic signed [31:0] u_1,
    input  logic signed [31:0] u_2,

    output logic signed [31:0] eps_damped_0,
    output logic signed [31:0] eps_damped_1,
    output logic signed [31:0] eps_damped_2,
    output logic signed [31:0] eps_residue_0,
    output logic signed [31:0] eps_residue_1,
    output logic signed [31:0] eps_residue_2,
    output logic signed [31:0] phi_c_0,
    output logic signed [31:0] phi_c_1,
    output logic signed [31:0] phi_c_2,
    output logic signed [31:0] eps_rec_0,
    output logic signed [31:0] eps_rec_1,
    output logic signed [31:0] eps_rec_2,
    output logic signed [31:0] x_rec_0,
    output logic signed [31:0] x_rec_1,
    output logic signed [31:0] x_rec_2
);
    always_comb begin
        if (care_c <= 32'sd0) begin
            eps_damped_0 = eps_raw_0;
            eps_damped_1 = eps_raw_1;
            eps_damped_2 = eps_raw_2;
        end else begin
            if (eps_raw_0 > care_c)       eps_damped_0 = eps_raw_0 - care_c;
            else if (eps_raw_0 < -care_c) eps_damped_0 = eps_raw_0 + care_c;
            else                          eps_damped_0 = 32'sd0;

            if (eps_raw_1 > care_c)       eps_damped_1 = eps_raw_1 - care_c;
            else if (eps_raw_1 < -care_c) eps_damped_1 = eps_raw_1 + care_c;
            else                          eps_damped_1 = 32'sd0;

            if (eps_raw_2 > care_c)       eps_damped_2 = eps_raw_2 - care_c;
            else if (eps_raw_2 < -care_c) eps_damped_2 = eps_raw_2 + care_c;
            else                          eps_damped_2 = 32'sd0;
        end

        eps_residue_0 = eps_raw_0 - eps_damped_0;
        eps_residue_1 = eps_raw_1 - eps_damped_1;
        eps_residue_2 = eps_raw_2 - eps_damped_2;

        phi_c_0 = x_pre_0 + xi_0 + u_0 + eps_damped_0;
        phi_c_1 = x_pre_1 + xi_1 + u_1 + eps_damped_1;
        phi_c_2 = x_pre_2 + xi_2 + u_2 + eps_damped_2;

        eps_rec_0 = eps_damped_0 + eps_residue_0;
        eps_rec_1 = eps_damped_1 + eps_residue_1;
        eps_rec_2 = eps_damped_2 + eps_residue_2;

        x_rec_0 = (phi_c_0 + eps_residue_0) - xi_0 - u_0 - eps_rec_0;
        x_rec_1 = (phi_c_1 + eps_residue_1) - xi_1 - u_1 - eps_rec_1;
        x_rec_2 = (phi_c_2 + eps_residue_2) - xi_2 - u_2 - eps_rec_2;
    end
endmodule

// ----------------------------------------------------------------------------
// 2. Palindromic 64-Bit Non-Linear Feistel Involution & Return-Bus Sluice
// ----------------------------------------------------------------------------
module feistel64_unit (
    input  logic [63:0] word_in,
    input  logic [31:0] key32,
    output logic [63:0] word_out
);
    logic [31:0] k1, k2;
    logic [31:0] l0, r0;
    logic [31:0] a_v0, a_v1, a_v2, a_v3, g1;
    logic [31:0] l1, r1;
    logic [31:0] b_v0, b_v1, b_v2, b_v3, g2;
    logic [31:0] l2, r2;
    logic [31:0] c_v0, c_v1, c_v2, c_v3, g3;
    logic [31:0] l3;
    logic [63:0] mul_a, mul_b, mul_c;

    assign l0 = word_in[63:32];
    assign r0 = word_in[31:0];

    always_comb begin
        k1 = key32 ^ 32'hA5A5_5A5A;
        k2 = ((key32 << 11) | (key32 >> 21)) ^ 32'h3C3C_C3C3;

        // Round 1: tau_k1 on (l0, r0) -> swap -> (r0, l0 ^ g1)
        a_v0  = r0 ^ k1;
        a_v1  = ((a_v0 << 7) | (a_v0 >> 25)) + 32'h9E37_79B9;
        a_v2  = a_v1 ^ ((a_v1 << 13) | (a_v1 >> 19));
        mul_a = {32'd0, a_v2} * 64'h0000_0000_85EB_CA6B;
        a_v3  = mul_a & 64'h0000_0000_FFFF_FFFF;
        g1    = a_v3 ^ (a_v2 >> 16);
        l1    = r0;
        r1    = l0 ^ g1;

        // Round 2: tau_k2 on (l1, r1) -> swap -> (r1, l1 ^ g2)
        b_v0  = r1 ^ k2;
        b_v1  = ((b_v0 << 7) | (b_v0 >> 25)) + 32'h9E37_79B9;
        b_v2  = b_v1 ^ ((b_v1 << 13) | (b_v1 >> 19));
        mul_b = {32'd0, b_v2} * 64'h0000_0000_85EB_CA6B;
        b_v3  = mul_b & 64'h0000_0000_FFFF_FFFF;
        g2    = b_v3 ^ (b_v2 >> 16);
        l2    = r1;
        r2    = l1 ^ g2;

        // Round 3: tau_k1 on (l2, r2) -> no final swap
        c_v0  = r2 ^ k1;
        c_v1  = ((c_v0 << 7) | (c_v0 >> 25)) + 32'h9E37_79B9;
        c_v2  = c_v1 ^ ((c_v1 << 13) | (c_v1 >> 19));
        mul_c = {32'd0, c_v2} * 64'h0000_0000_85EB_CA6B;
        c_v3  = mul_c & 64'h0000_0000_FFFF_FFFF;
        g3    = c_v3 ^ (c_v2 >> 16);
        l3    = l2 ^ g3;

        word_out = {l3, r2};
    end
endmodule

module feistel64_return_sluice (
    input  logic [63:0] orig_word,
    input  logic [31:0] tx_key32,
    input  logic [63:0] bus_fault_xor,
    input  logic [31:0] rx_key32,
    output logic [63:0] tx_bus_word,
    output logic [63:0] recovered_word,
    output logic [63:0] return_xor_diff,
    output logic        trinity_xor_ok
);
    logic [63:0] rx_wire;

    feistel64_unit u_tx (
        .word_in  (orig_word),
        .key32    (tx_key32),
        .word_out (tx_bus_word)
    );

    assign rx_wire = tx_bus_word ^ bus_fault_xor;

    feistel64_unit u_rx (
        .word_in  (rx_wire),
        .key32    (rx_key32),
        .word_out (recovered_word)
    );

    assign return_xor_diff = recovered_word ^ orig_word;
    assign trinity_xor_ok  = (return_xor_diff == 64'd0);
endmodule

// ----------------------------------------------------------------------------
// 3. Discrete Clock-Coordinate & Settling Guard
// ----------------------------------------------------------------------------
module clock_coordinate_guard #(
    parameter logic [63:0] START_N = 64'd0
) (
    input  logic        clk,
    input  logic        rst_n,
    input  logic        step_en,
    input  logic [63:0] incoming_n,
    input  logic [63:0] n_star_limit,
    input  logic [15:0] tau_hold_min,
    input  logic        candidate_valid,
    input  logic        candidate_changed,
    input  logic        commit_attempt,

    output logic [63:0] current_n,
    output logic [15:0] hold_cnt,
    output logic        coord_fault,
    output logic        hold_violation,
    output logic        window_expired,
    output logic        cycle_window_ok
);
    logic [63:0] q_expected_n;
    logic [15:0] q_hold_cnt;
    logic        q_coord_fault;
    logic [63:0] q_current_n;
    logic        q_hold_viol;
    logic        q_win_exp;
    logic        q_win_ok;

    logic [63:0] d_expected_n;
    logic [15:0] d_hold_cnt;
    logic        d_coord_fault;
    logic        d_hold_viol;
    logic        d_win_exp;
    logic        d_win_ok;
    logic        win_open;
    logic        hold_ok;

    always_comb begin
        d_expected_n  = q_expected_n;
        d_hold_cnt    = q_hold_cnt;
        d_coord_fault = q_coord_fault;
        d_hold_viol   = 1'b0;
        d_win_exp     = 1'b0;
        d_win_ok      = 1'b0;
        win_open      = 1'b0;
        hold_ok       = 1'b0;

        if (q_coord_fault || (incoming_n != q_expected_n) || (q_expected_n == 64'hFFFF_FFFF_FFFF_FFFF)) begin
            d_coord_fault = 1'b1;
        end else begin
            d_expected_n = q_expected_n + 64'd1;
            if (!candidate_valid || candidate_changed) begin
                d_hold_cnt = 16'd0;
            end else if (q_hold_cnt < 16'hFFFF) begin
                d_hold_cnt = q_hold_cnt + 16'd1;
            end

            win_open    = (incoming_n < n_star_limit);
            hold_ok     = (d_hold_cnt >= tau_hold_min);
            d_win_exp   = !win_open;
            d_hold_viol = commit_attempt && win_open && !hold_ok;
            d_win_ok    = candidate_valid && !candidate_changed && win_open && hold_ok;
        end
    end

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            q_expected_n  <= START_N;
            q_hold_cnt    <= 16'd0;
            q_coord_fault <= 1'b0;
            q_current_n   <= 64'd0;
            q_hold_viol   <= 1'b0;
            q_win_exp     <= 1'b0;
            q_win_ok      <= 1'b0;
        end else if (step_en) begin
            q_expected_n  <= d_expected_n;
            q_hold_cnt    <= d_hold_cnt;
            q_coord_fault <= d_coord_fault;
            q_current_n   <= incoming_n;
            q_hold_viol   <= d_hold_viol;
            q_win_exp     <= d_win_exp;
            q_win_ok      <= d_win_ok;
        end
    end

    assign current_n       = q_current_n;
    assign hold_cnt        = q_hold_cnt;
    assign coord_fault     = q_coord_fault;
    assign hold_violation  = q_hold_viol;
    assign window_expired  = q_win_exp;
    assign cycle_window_ok = q_win_ok;
endmodule

// ----------------------------------------------------------------------------
// 4. Non-Erasing 64x256-Bit Finite Boundary Ring Bank (Unified Verdict Codes)
// ----------------------------------------------------------------------------
module finite_boundary_ring64 (
    input  logic        clk,
    input  logic        rst_n,
    input  logic        step_en,
    input  logic        commit_req,
    input  logic        zero_residual_ok,
    input  logic        trinity_xor_ok,
    input  logic        anomaly_trap_req,
    input  logic        l01_drain_ack,
    input  logic        l01_reset_fuse,
    input  logic [63:0] l01_seal,
    input  logic [255:0] frame_in,

    output logic [7:0]  verdict,
    output logic [15:0] rail_mv,
    output logic [6:0]  used_slots,
    output logic        monotone_or_fuse,
    output logic [63:0] total_committed_ever,
    output logic [63:0] total_archived_ever
);
    localparam logic [7:0] VERDICT_KILL = 8'h00;
    localparam logic [7:0] VERDICT_TRAP = 8'h3C;
    localparam logic [7:0] VERDICT_HOLD = 8'h5A;
    localparam logic [7:0] VERDICT_OPEN = 8'hA5;
    localparam logic [63:0] L01_CANONICAL_TOKEN = 64'h5249_534F_525F_4C31;

    logic [255:0] ring_mem [0:63];
    logic [5:0]   q_wr_ptr, q_rd_ptr;
    logic [6:0]   q_used_slots;
    logic [6:0]   eff_used;
    logic         q_fuse;
    logic [7:0]   q_verdict;
    logic [15:0]  q_rail_mv;
    logic [63:0]  q_committed_ever;
    logic [63:0]  q_archived_ever;

    logic drain_auth_bad;
    assign drain_auth_bad = l01_drain_ack && (l01_seal != L01_CANONICAL_TOKEN);
    assign eff_used = (l01_drain_ack && (l01_seal == L01_CANONICAL_TOKEN) && (q_used_slots > 7'd0))
                    ? (q_used_slots - 7'd1) : q_used_slots;

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            q_wr_ptr         <= 6'd0;
            q_rd_ptr         <= 6'd0;
            q_used_slots     <= 7'd0;
            q_fuse           <= 1'b0;
            q_verdict        <= VERDICT_HOLD;
            q_rail_mv        <= 16'd0;
            q_committed_ever <= 64'd0;
            q_archived_ever  <= 64'd0;
        end else if (step_en) begin
            if (l01_drain_ack && (l01_seal == L01_CANONICAL_TOKEN) && (q_used_slots > 7'd0)) begin
                q_rd_ptr        <= q_rd_ptr + 6'd1;
                q_used_slots    <= eff_used;
                q_archived_ever <= q_archived_ever + 64'd1;
            end

            if (drain_auth_bad) begin
                q_fuse    <= 1'b1;
                q_verdict <= VERDICT_KILL;
                q_rail_mv <= 16'd0;
            end else if (l01_reset_fuse && !commit_req) begin
                if ((l01_seal == L01_CANONICAL_TOKEN) && (eff_used < 7'd64)) begin
                    q_fuse    <= 1'b0;
                    q_verdict <= VERDICT_HOLD;
                    q_rail_mv <= 16'd0;
                end else begin
                    q_fuse    <= 1'b1;
                    q_verdict <= VERDICT_KILL;
                    q_rail_mv <= 16'd0;
                end
            end else if (q_fuse) begin
                q_verdict <= VERDICT_KILL;
                q_rail_mv <= 16'd0;
            end else if (commit_req) begin
                if (eff_used >= 7'd64) begin
                    q_fuse    <= 1'b1;
                    q_verdict <= VERDICT_KILL;
                    q_rail_mv <= 16'd0;
                end else if (anomaly_trap_req) begin
                    q_verdict <= VERDICT_TRAP;
                    q_rail_mv <= 16'd0;
                end else if (!zero_residual_ok || !trinity_xor_ok || (l01_seal == 64'd0)) begin
                    q_verdict <= VERDICT_HOLD;
                    q_rail_mv <= 16'd0;
                end else begin
                    ring_mem[q_wr_ptr] <= frame_in;
                    q_wr_ptr           <= q_wr_ptr + 6'd1;
                    q_used_slots       <= eff_used + 7'd1;
                    q_committed_ever   <= q_committed_ever + 64'd1;
                    q_verdict          <= VERDICT_OPEN;
                    q_rail_mv          <= 16'd5000;
                end
            end else begin
                q_verdict <= anomaly_trap_req ? VERDICT_TRAP : VERDICT_HOLD;
                q_rail_mv <= 16'd0;
            end
        end
    end

    assign verdict              = q_verdict;
    assign rail_mv              = q_rail_mv;
    assign used_slots           = q_used_slots;
    assign monotone_or_fuse     = q_fuse;
    assign total_committed_ever = q_committed_ever;
    assign total_archived_ever  = q_archived_ever;
endmodule

// ----------------------------------------------------------------------------
// 5A. Exact 8-Point Walsh-Hadamard Spectral Sluice (64-bit, 0 overflow)
// ----------------------------------------------------------------------------
module wht8_spectral_sluice (
    input  logic signed [31:0] x0, input logic signed [31:0] x1,
    input  logic signed [31:0] x2, input logic signed [31:0] x3,
    input  logic signed [31:0] x4, input logic signed [31:0] x5,
    input  logic signed [31:0] x6, input logic signed [31:0] x7,
    input  logic signed [63:0] fault_f0,

    output logic signed [63:0] f0, output logic signed [63:0] f1,
    output logic signed [63:0] f2, output logic signed [63:0] f3,
    output logic signed [63:0] f4, output logic signed [63:0] f5,
    output logic signed [63:0] f6, output logic signed [63:0] f7,
    output logic               roundtrip_and_parseval_ok
);
    logic signed [63:0] a0, a1, a2, a3, a4, a5, a6, a7;
    logic signed [63:0] b0, b1, b2, b3, b4, b5, b6, b7;
    logic signed [63:0] rx0;
    logic signed [63:0] r1_0, r1_1, r1_2, r1_3, r1_4, r1_5, r1_6, r1_7;
    logic signed [63:0] r2_0, r2_1, r2_2, r2_3, r2_4, r2_5, r2_6, r2_7;
    logic signed [63:0] bk0, bk1, bk2, bk3, bk4, bk5, bk6, bk7;
    logic signed [63:0] sx0, sx1, sx2, sx3, sx4, sx5, sx6, sx7;
    localparam logic signed [63:0] WHT8_MAX_TIME = 64'sd67108864;
    localparam logic signed [63:0] WHT8_MAX_FREQ = 64'sd536870912;
    logic [63:0]        e_time, e_freq;
    logic               bound_ok, rt_ok;

    always_comb begin
        sx0 = x0; sx1 = x1; sx2 = x2; sx3 = x3;
        sx4 = x4; sx5 = x5; sx6 = x6; sx7 = x7;

        a0 = sx0 + sx1; a1 = sx0 - sx1;
        a2 = sx2 + sx3; a3 = sx2 - sx3;
        a4 = sx4 + sx5; a5 = sx4 - sx5;
        a6 = sx6 + sx7; a7 = sx6 - sx7;

        b0 = a0 + a2; b1 = a1 + a3; b2 = a0 - a2; b3 = a1 - a3;
        b4 = a4 + a6; b5 = a5 + a7; b6 = a4 - a6; b7 = a5 - a7;

        f0 = b0 + b4; f1 = b1 + b5; f2 = b2 + b6; f3 = b3 + b7;
        f4 = b0 - b4; f5 = b1 - b5; f6 = b2 - b6; f7 = b3 - b7;

        rx0  = f0 + fault_f0;
        r1_0 = rx0 + f1; r1_1 = rx0 - f1;
        r1_2 = f2  + f3; r1_3 = f2  - f3;
        r1_4 = f4  + f5; r1_5 = f4  - f5;
        r1_6 = f6  + f7; r1_7 = f6  - f7;

        r2_0 = r1_0 + r1_2; r2_1 = r1_1 + r1_3; r2_2 = r1_0 - r1_2; r2_3 = r1_1 - r1_3;
        r2_4 = r1_4 + r1_6; r2_5 = r1_5 + r1_7; r2_6 = r1_4 - r1_6; r2_7 = r1_5 - r1_7;

        bk0 = r2_0 + r2_4; bk1 = r2_1 + r2_5; bk2 = r2_2 + r2_6; bk3 = r2_3 + r2_7;
        bk4 = r2_0 - r2_4; bk5 = r2_1 - r2_5; bk6 = r2_2 - r2_6; bk7 = r2_3 - r2_7;

        rt_ok = (bk0 == sx0 * 64'sd8) && (bk1 == sx1 * 64'sd8)
             && (bk2 == sx2 * 64'sd8) && (bk3 == sx3 * 64'sd8)
             && (bk4 == sx4 * 64'sd8) && (bk5 == sx5 * 64'sd8)
             && (bk6 == sx6 * 64'sd8) && (bk7 == sx7 * 64'sd8);

        e_time = (sx0 * sx0) + (sx1 * sx1) + (sx2 * sx2) + (sx3 * sx3)
               + (sx4 * sx4) + (sx5 * sx5) + (sx6 * sx6) + (sx7 * sx7);
        e_freq = (rx0 * rx0) + (f1 * f1) + (f2 * f2) + (f3 * f3)
               + (f4 * f4)   + (f5 * f5) + (f6 * f6) + (f7 * f7);

        bound_ok = (sx0 >= -WHT8_MAX_TIME) && (sx0 <= WHT8_MAX_TIME)
                && (sx1 >= -WHT8_MAX_TIME) && (sx1 <= WHT8_MAX_TIME)
                && (sx2 >= -WHT8_MAX_TIME) && (sx2 <= WHT8_MAX_TIME)
                && (sx3 >= -WHT8_MAX_TIME) && (sx3 <= WHT8_MAX_TIME)
                && (sx4 >= -WHT8_MAX_TIME) && (sx4 <= WHT8_MAX_TIME)
                && (sx5 >= -WHT8_MAX_TIME) && (sx5 <= WHT8_MAX_TIME)
                && (sx6 >= -WHT8_MAX_TIME) && (sx6 <= WHT8_MAX_TIME)
                && (sx7 >= -WHT8_MAX_TIME) && (sx7 <= WHT8_MAX_TIME)
                && (rx0 >= -WHT8_MAX_FREQ) && (rx0 <= WHT8_MAX_FREQ);

        roundtrip_and_parseval_ok = bound_ok && rt_ok && (e_freq == (e_time << 3));
    end
endmodule

// ----------------------------------------------------------------------------
// 5B. Division-Free 8-Point NTT / INTT over Fermat Prime p = 65537
// ----------------------------------------------------------------------------
module ntt_bfly_65537 (
    input  logic [16:0] u_in,
    input  logic [16:0] v_in,
    input  logic [16:0] w_in,
    output logic [16:0] u_out,
    output logic [16:0] v_out
);
    localparam logic [16:0] MOD_P = 17'd65537;
    logic [16:0]        u_red, v_red, w_red;
    logic [31:0]        prod;
    logic [15:0]        prod_lo, prod_hi;
    logic signed [17:0] diff_s;
    logic [16:0]        t_val;
    logic [17:0]        sum_raw;

    assign u_red   = (u_in >= MOD_P) ? (u_in - MOD_P) : u_in;
    assign v_red   = (v_in >= MOD_P) ? (v_in - MOD_P) : v_in;
    assign w_red   = (w_in >= MOD_P) ? (w_in - MOD_P) : w_in;
    assign prod    = (v_red & 17'h0FFFF) * (w_red & 17'h0FFFF);
    assign prod_lo = prod & 32'h0000_FFFF;
    assign prod_hi = prod >> 16;

    always_comb begin
        diff_s = $signed({2'b00, prod_lo}) - $signed({2'b00, prod_hi});

        if ((v_red == 17'd65536) && (w_red == 17'd65536)) begin
            t_val = 17'd1;
        end else if (v_red == 17'd65536) begin
            t_val = (w_red == 17'd0) ? 17'd0 : (MOD_P - w_red);
        end else if (w_red == 17'd65536) begin
            t_val = (v_red == 17'd0) ? 17'd0 : (MOD_P - v_red);
        end else if (diff_s < 18'sd0) begin
            t_val = diff_s + 18'sd65537;
        end else begin
            t_val = diff_s;
        end

        sum_raw = {1'b0, u_red} + {1'b0, t_val};
        u_out   = (sum_raw >= 18'd65537) ? (sum_raw - 18'd65537) : sum_raw;
        v_out   = (u_red >= t_val) ? (u_red - t_val) : (u_red + MOD_P - t_val);
    end
endmodule

module ntt_scale_inv8_65537 (
    input  logic [16:0] val_in,
    input  logic        inv_mode,
    output logic [16:0] val_out
);
    localparam logic [16:0] MOD_P   = 17'd65537;
    localparam logic [16:0] INV_N_8 = 17'd57345;
    logic [31:0]        prod;
    logic [15:0]        prod_lo, prod_hi;
    logic signed [17:0] diff_s;
    logic [16:0]        scaled;

    logic [16:0] val_red;
    assign val_red = (val_in >= MOD_P) ? (val_in - MOD_P) : val_in;
    assign prod    = (val_red & 17'h0FFFF) * 16'd57345;
    assign prod_lo = prod & 32'h0000_FFFF;
    assign prod_hi = prod >> 16;

    always_comb begin
        diff_s = $signed({2'b00, prod_lo}) - $signed({2'b00, prod_hi});
        if (val_red == 17'd65536) begin
            scaled = MOD_P - INV_N_8;
        end else if (diff_s < 18'sd0) begin
            scaled = diff_s + 18'sd65537;
        end else begin
            scaled = diff_s;
        end
        val_out = inv_mode ? scaled : val_red;
    end
endmodule

module ntt8_sluice_65537 (
    input  logic        clk,
    input  logic        rst_n,
    input  logic        valid_in,
    input  logic        inv_mode,
    input  logic [16:0] in0, input logic [16:0] in1,
    input  logic [16:0] in2, input logic [16:0] in3,
    input  logic [16:0] in4, input logic [16:0] in5,
    input  logic [16:0] in6, input logic [16:0] in7,

    output logic        valid_out,
    output logic [16:0] out0, output logic [16:0] out1,
    output logic [16:0] out2, output logic [16:0] out3,
    output logic [16:0] out4, output logic [16:0] out5,
    output logic [16:0] out6, output logic [16:0] out7
);
    logic [16:0] w0, w1, w2, w3;
    logic [16:0] s1_0, s1_1, s1_2, s1_3, s1_4, s1_5, s1_6, s1_7;
    logic [16:0] s2_0, s2_1, s2_2, s2_3, s2_4, s2_5, s2_6, s2_7;
    logic [16:0] s3_0, s3_1, s3_2, s3_3, s3_4, s3_5, s3_6, s3_7;
    logic [16:0] c0, c1, c2, c3, c4, c5, c6, c7;

    assign w0 = 17'd1;
    assign w1 = inv_mode ? 17'd61441 : 17'd16;
    assign w2 = inv_mode ? 17'd65281 : 17'd256;
    assign w3 = inv_mode ? 17'd65521 : 17'd4096;

    // Stage 1 (bit-reversed input pairs: (0,4), (2,6), (1,5), (3,7))
    ntt_bfly_65537 b10 (.u_in(in0), .v_in(in4), .w_in(w0), .u_out(s1_0), .v_out(s1_1));
    ntt_bfly_65537 b11 (.u_in(in2), .v_in(in6), .w_in(w0), .u_out(s1_2), .v_out(s1_3));
    ntt_bfly_65537 b12 (.u_in(in1), .v_in(in5), .w_in(w0), .u_out(s1_4), .v_out(s1_5));
    ntt_bfly_65537 b13 (.u_in(in3), .v_in(in7), .w_in(w0), .u_out(s1_6), .v_out(s1_7));

    // Stage 2
    ntt_bfly_65537 b20 (.u_in(s1_0), .v_in(s1_2), .w_in(w0), .u_out(s2_0), .v_out(s2_2));
    ntt_bfly_65537 b21 (.u_in(s1_1), .v_in(s1_3), .w_in(w2), .u_out(s2_1), .v_out(s2_3));
    ntt_bfly_65537 b22 (.u_in(s1_4), .v_in(s1_6), .w_in(w0), .u_out(s2_4), .v_out(s2_6));
    ntt_bfly_65537 b23 (.u_in(s1_5), .v_in(s1_7), .w_in(w2), .u_out(s2_5), .v_out(s2_7));

    // Stage 3
    ntt_bfly_65537 b30 (.u_in(s2_0), .v_in(s2_4), .w_in(w0), .u_out(s3_0), .v_out(s3_4));
    ntt_bfly_65537 b31 (.u_in(s2_1), .v_in(s2_5), .w_in(w1), .u_out(s3_1), .v_out(s3_5));
    ntt_bfly_65537 b32 (.u_in(s2_2), .v_in(s2_6), .w_in(w2), .u_out(s3_2), .v_out(s3_6));
    ntt_bfly_65537 b33 (.u_in(s2_3), .v_in(s2_7), .w_in(w3), .u_out(s3_3), .v_out(s3_7));

    // Division-free 8^-1 mod 65537 scaling on inverse pass
    ntt_scale_inv8_65537 sc0 (.val_in(s3_0), .inv_mode(inv_mode), .val_out(c0));
    ntt_scale_inv8_65537 sc1 (.val_in(s3_1), .inv_mode(inv_mode), .val_out(c1));
    ntt_scale_inv8_65537 sc2 (.val_in(s3_2), .inv_mode(inv_mode), .val_out(c2));
    ntt_scale_inv8_65537 sc3 (.val_in(s3_3), .inv_mode(inv_mode), .val_out(c3));
    ntt_scale_inv8_65537 sc4 (.val_in(s3_4), .inv_mode(inv_mode), .val_out(c4));
    ntt_scale_inv8_65537 sc5 (.val_in(s3_5), .inv_mode(inv_mode), .val_out(c5));
    ntt_scale_inv8_65537 sc6 (.val_in(s3_6), .inv_mode(inv_mode), .val_out(c6));
    ntt_scale_inv8_65537 sc7 (.val_in(s3_7), .inv_mode(inv_mode), .val_out(c7));

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            valid_out <= 1'b0;
            out0 <= 17'd0; out1 <= 17'd0; out2 <= 17'd0; out3 <= 17'd0;
            out4 <= 17'd0; out5 <= 17'd0; out6 <= 17'd0; out7 <= 17'd0;
        end else begin
            valid_out <= valid_in;
            if (valid_in) begin
                out0 <= c0; out1 <= c1; out2 <= c2; out3 <= c3;
                out4 <= c4; out5 <= c5; out6 <= c6; out7 <= c7;
            end else begin
                out0 <= 17'd0; out1 <= 17'd0; out2 <= 17'd0; out3 <= 17'd0;
                out4 <= 17'd0; out5 <= 17'd0; out6 <= 17'd0; out7 <= 17'd0;
            end
        end
    end
endmodule
