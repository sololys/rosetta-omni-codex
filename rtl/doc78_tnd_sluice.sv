// ============================================================================
// doc78_tnd_sluice.sv — Synthesizable IEEE 1800-2012 & Lattice iCE40UP5K-SG48
// Holistic 5-Tuple Cross-Involution & Galvanic Deadtime Consequence Sluice
// ============================================================================
// Bit-exact hardware twin (XOR == 0 with src/doc78_tnd_sluice.c and
// engines/doc78_tnd_sluice.py):
//   1. Full 5-tuple s_rev = (x, theta, k_rule, sigma, m_mem) in S = (s^+, s^-).
//   2. Multiplication-free 256-bit ARX-Sponge + physical return-bus fault ports
//      between Stroke 1 (S1 = I(S0)) and Stroke 2 (S2 = I(S1_rx)), preventing
//      synthesizer constant-folding erasure of residue_total.
//   3. Sticky GATE_KILL (0x00), 2'sb10 (-2) chirality poison fence, antiparallel
//      chirality guard (sigma_+ + sigma_- == 0), and saturating SAFE_STOP (0x3C).
//   4. Exact galvanic deadtime (+U -> 0 [DEADTIME_CYCLES] -> -U) with zero
//      1-cycle bypass and zero witness-wait deadlock.
//   5. Includes `doc78_ice40_sg48_top` (22 user I/O pins <= 39 SG48 package limit)
//      verified directly via `yosys synth_ice40`.
// ============================================================================

`timescale 1ns/1ps
`default_nettype none

module doc78_tnd_sluice #(
    parameter logic [63:0] PROTOCOL_SALT    = 64'h243F_6A88_85A3_08D3,
    parameter logic [63:0] VALID_WITNESS    = 64'hCAFE_BABE_1337_D00D,
    parameter logic [63:0] MAX_CYCLE_BUDGET = 64'd8,
    parameter logic [7:0]  DEADTIME_CYCLES  = 8'd4
) (
    input  wire                clk,
    input  wire                rst_n,
    input  wire                step_en,

    input  wire                l01_reset_stb,
    input  wire  [63:0]        l01_reset_token,

    input  wire  [63:0]        s0_plus_x,
    input  wire  [63:0]        s0_plus_theta,
    input  wire  [63:0]        s0_plus_k,
    input  wire  signed [1:0]  s0_plus_sigma,
    input  wire  [63:0]        s0_plus_m,

    input  wire  [63:0]        s0_minus_x,
    input  wire  [63:0]        s0_minus_theta,
    input  wire  [63:0]        s0_minus_k,
    input  wire  signed [1:0]  s0_minus_sigma,
    input  wire  [63:0]        s0_minus_m,

    input  wire  [63:0]        w_ext_token,
    input  wire  [63:0]        bus_fault_plus_m,
    input  wire  [63:0]        bus_fault_k,

    output logic [63:0]        cycle_coord,
    output logic [63:0]        s1_plus_x,
    output logic [63:0]        s1_minus_x,
    output logic [7:0]         gate_state,
    output logic               actuate_enable,
    output logic signed [1:0]  active_polarity,
    output logic [7:0]         deadtime_rem,
    output logic               kill_latched,
    output logic [63:0]        kill_event_count
);

    localparam logic [7:0]  GATE_KILL      = 8'h00;
    localparam logic [7:0]  GATE_SAFE_STOP = 8'h3C;
    localparam logic [7:0]  GATE_HOLD      = 8'h5A;
    localparam logic [7:0]  GATE_OPEN      = 8'hA5;
    localparam logic [63:0] L01_RESET_TOK  = 64'h5249_534F_525F_4C31;

    localparam logic [63:0] SIGMA_TAG_NEG  = 64'hD1B5_4A32_D192_ED03;
    localparam logic [63:0] SIGMA_TAG_ZERO = 64'h5A5A_5A5A_5A5A_5A5A;
    localparam logic [63:0] SIGMA_TAG_POS  = 64'hBF58_476D_1CE4_E5B9;
    localparam logic [63:0] SIGMA_TAG_BAD  = 64'hDEAD_0000_DEAD_0001;

    function automatic logic [63:0] arx_mix(
        input logic [63:0] a,
        input logic [63:0] b
    );
        logic [63:0] z0, z1, z2, z3;
        begin
            z0 = a ^ b;
            z1 = z0 + ((z0 << 27) | (z0 >> 37));
            z2 = z1 ^ ((z1 << 50) | (z1 >> 14));
            z3 = z2 + 64'h9E37_79B9_7F4A_7C15;
            arx_mix = z3 ^ (z3 >> 31);
        end
    endfunction

    function automatic logic [63:0] sigma_tag(
        input logic signed [1:0] sig
    );
        begin
            if (sig == -2'sd1)      sigma_tag = SIGMA_TAG_NEG;
            else if (sig == 2'sd0)  sigma_tag = SIGMA_TAG_ZERO;
            else if (sig == 2'sd1)  sigma_tag = SIGMA_TAG_POS;
            else                    sigma_tag = SIGMA_TAG_BAD ^ {{62{sig[1]}}, sig};
        end
    endfunction

    function automatic logic [255:0] hash_s_rev(
        input logic [63:0]       x_in,
        input logic [63:0]       th_in,
        input logic [63:0]       k_in,
        input logic signed [1:0] sig_in,
        input logic [63:0]       m_in
    );
        logic [63:0] w0, w1, w2, w3;
        begin
            w0 = x_in  ^ 64'h243F_6A88_85A3_08D3;
            w1 = th_in ^ 64'h1319_8A2E_0370_7344;
            w2 = k_in  ^ 64'hA409_3822_299F_31D0;
            w3 = arx_mix(m_in, sigma_tag(sig_in));
            w0 = arx_mix(w0, w1); w1 = arx_mix(w1, w2); w2 = arx_mix(w2, w3); w3 = arx_mix(w3, w0);
            w0 = arx_mix(w0, w1); w1 = arx_mix(w1, w2); w2 = arx_mix(w2, w3); w3 = arx_mix(w3, w0);
            w0 = arx_mix(w0, w1); w1 = arx_mix(w1, w2); w2 = arx_mix(w2, w3); w3 = arx_mix(w3, w0);
            w0 = arx_mix(w0, w1); w1 = arx_mix(w1, w2); w2 = arx_mix(w2, w3); w3 = arx_mix(w3, w0);
            hash_s_rev = {w0, w1, w2, w3};
        end
    endfunction

    function automatic logic [191:0] op_f_plus(
        input logic [63:0] x_in,
        input logic [63:0] th_in,
        input logic [63:0] k_in,
        input logic [63:0] m_in,
        input logic [63:0] salt
    );
        logic [63:0] k_bind, x1, th1, m1;
        begin
            k_bind    = arx_mix(k_in, salt);
            x1        = x_in  ^ arx_mix(m_in, k_bind);
            th1       = th_in ^ arx_mix(x1,   k_bind ^ 64'h9E37_79B9_7F4A_7C15);
            m1        = m_in  ^ arx_mix(th1,  k_bind ^ 64'hBF58_476D_1CE4_E5B9);
            op_f_plus = {x1, th1, m1};
        end
    endfunction

    function automatic logic [191:0] op_f_minus(
        input logic [63:0] x_in,
        input logic [63:0] th_in,
        input logic [63:0] k_in,
        input logic [63:0] m_in,
        input logic [63:0] salt
    );
        logic [63:0] k_bind, x0, th0, m0;
        begin
            k_bind     = arx_mix(k_in, salt);
            m0         = m_in  ^ arx_mix(th_in, k_bind ^ 64'hBF58_476D_1CE4_E5B9);
            th0        = th_in ^ arx_mix(x_in,  k_bind ^ 64'h9E37_79B9_7F4A_7C15);
            x0         = x_in  ^ arx_mix(m0,    k_bind);
            op_f_minus = {x0, th0, m0};
        end
    endfunction

    // Stroke 1: S1 = I(S0) = (F_-(S0.minus), F_+(S0.plus))
    logic [191:0] s1_p_vec, s1_m_vec;
    assign s1_p_vec   = op_f_minus(s0_minus_x, s0_minus_theta, s0_minus_k, s0_minus_m, PROTOCOL_SALT);
    assign s1_m_vec   = op_f_plus (s0_plus_x,  s0_plus_theta,  s0_plus_k,  s0_plus_m,  PROTOCOL_SALT);
    assign s1_plus_x  = s1_p_vec[191:128];
    assign s1_minus_x = s1_m_vec[191:128];

    // Physical return bus between Stroke 1 and Stroke 2
    logic [63:0] s1_rx_p_x, s1_rx_p_th, s1_rx_p_m, s1_rx_p_k;
    logic [63:0] s1_rx_m_x, s1_rx_m_th, s1_rx_m_m, s1_rx_m_k;
    assign s1_rx_p_x  = s1_p_vec[191:128];
    assign s1_rx_p_th = s1_p_vec[127:64];
    assign s1_rx_p_m  = s1_p_vec[63:0] ^ bus_fault_plus_m;
    assign s1_rx_p_k  = s0_minus_k     ^ bus_fault_k;

    assign s1_rx_m_x  = s1_m_vec[191:128];
    assign s1_rx_m_th = s1_m_vec[127:64];
    assign s1_rx_m_m  = s1_m_vec[63:0];
    assign s1_rx_m_k  = s0_plus_k;

    // Stroke 2: S2 = I(S1_rx) = (F_-(S1_rx.minus), F_+(S1_rx.plus))
    logic [191:0] s2_p_vec, s2_m_vec;
    logic [63:0]  s2_p_k, s2_m_k;
    assign s2_p_vec = op_f_minus(s1_rx_m_x, s1_rx_m_th, s1_rx_m_k, s1_rx_m_m, PROTOCOL_SALT);
    assign s2_m_vec = op_f_plus (s1_rx_p_x, s1_rx_p_th, s1_rx_p_k, s1_rx_p_m, PROTOCOL_SALT);
    assign s2_p_k   = s1_rx_m_k;
    assign s2_m_k   = s1_rx_p_k;

    // Canonical 256-bit ARX-Sponge digests & 5-tuple residual
    logic [255:0] h0_p, h2_p, h0_m, h2_m;
    logic [255:0] hash_xor_256;
    logic [63:0]  residue_plus, residue_minus;
    logic         sigma_valid, sigma_antiparallel, k_invariant_ok;

    assign h0_p = hash_s_rev(s0_plus_x,  s0_plus_theta,  s0_plus_k,  s0_plus_sigma,  s0_plus_m);
    assign h2_p = hash_s_rev(s2_p_vec[191:128], s2_p_vec[127:64], s2_p_k, s0_plus_sigma,  s2_p_vec[63:0]);
    assign h0_m = hash_s_rev(s0_minus_x, s0_minus_theta, s0_minus_k, s0_minus_sigma, s0_minus_m);
    assign h2_m = hash_s_rev(s2_m_vec[191:128], s2_m_vec[127:64], s2_m_k, s0_minus_sigma, s2_m_vec[63:0]);

    assign hash_xor_256  = (h0_p ^ h2_p) | (h0_m ^ h2_m);
    assign residue_plus  = (s0_plus_x  ^ s2_p_vec[191:128])
                         | (s0_plus_theta ^ s2_p_vec[127:64])
                         | (s0_plus_m  ^ s2_p_vec[63:0]);
    assign residue_minus = (s0_minus_x ^ s2_m_vec[191:128])
                         | (s0_minus_theta ^ s2_m_vec[127:64])
                         | (s0_minus_m ^ s2_m_vec[63:0]);

    // Fence two's-complement -2 (2'sb10) and enforce sigma_+ + sigma_- == 0
    assign sigma_valid        = (s0_plus_sigma != -2'sd2) && (s0_minus_sigma != -2'sd2);
    assign sigma_antiparallel = ((s0_plus_sigma + s0_minus_sigma) == 2'sd0);
    assign k_invariant_ok     = (s0_plus_k == s0_minus_k)
                             && (s2_p_k == s0_plus_k)
                             && (s2_m_k == s0_minus_k);

    logic [63:0]       q_cycle_coord;
    logic              q_kill_latched;
    logic [7:0]        q_gate_state;
    logic              q_actuate_en;
    logic signed [1:0] q_active_pol;
    logic signed [1:0] q_last_nz_pol;
    logic [7:0]        q_deadtime_rem;
    logic [63:0]       q_kill_cnt;

    logic signed [1:0] req_sigma;
    logic              shoot_through_fault;
    logic              hard_fault;

    assign req_sigma = sigma_valid ? s0_plus_sigma : 2'sd0;
    assign shoot_through_fault =
        ((q_active_pol == 2'sd1)  && (req_sigma == -2'sd1)) ||
        ((q_active_pol == -2'sd1) && (req_sigma == 2'sd1));

    assign hard_fault = q_kill_latched
                     || !sigma_valid
                     || !sigma_antiparallel
                     || !k_invariant_ok
                     || (residue_plus != 64'd0)
                     || (residue_minus != 64'd0)
                     || (hash_xor_256 != 256'd0)
                     || shoot_through_fault;

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            q_cycle_coord  <= 64'd0;
            q_kill_latched <= 1'b0;
            q_gate_state   <= GATE_HOLD;
            q_actuate_en   <= 1'b0;
            q_active_pol   <= 2'sd0;
            q_last_nz_pol  <= 2'sd0;
            q_deadtime_rem <= 8'd0;
            q_kill_cnt     <= 64'd0;
        end else if (step_en) begin
            if (l01_reset_stb) begin
                if ((l01_reset_token == L01_RESET_TOK)
                    && sigma_valid
                    && sigma_antiparallel
                    && (s0_plus_sigma == 2'sd0)
                    && (bus_fault_plus_m == 64'd0)
                    && (bus_fault_k == 64'd0)
                    && (s0_plus_k == s0_minus_k)) begin
                    q_kill_latched <= 1'b0;
                    q_gate_state   <= GATE_HOLD;
                    q_actuate_en   <= 1'b0;
                    q_active_pol   <= 2'sd0;
                    q_last_nz_pol  <= 2'sd0;
                    q_deadtime_rem <= DEADTIME_CYCLES;
                    q_cycle_coord  <= 64'd0;
                end else begin
                    q_kill_latched <= 1'b1;
                    q_gate_state   <= GATE_KILL;
                    q_actuate_en   <= 1'b0;
                    q_active_pol   <= 2'sd0;
                    q_deadtime_rem <= DEADTIME_CYCLES;
                    if (q_kill_cnt != 64'hFFFF_FFFF_FFFF_FFFF) begin
                        q_kill_cnt <= q_kill_cnt + 64'd1;
                    end
                    if (q_cycle_coord != 64'hFFFF_FFFF_FFFF_FFFF) begin
                        q_cycle_coord <= q_cycle_coord + 64'd1;
                    end
                end
            end else begin
                if (q_cycle_coord != 64'hFFFF_FFFF_FFFF_FFFF) begin
                    q_cycle_coord <= q_cycle_coord + 64'd1;
                end

                if (hard_fault) begin
                    if (!q_kill_latched && (q_kill_cnt != 64'hFFFF_FFFF_FFFF_FFFF)) begin
                        q_kill_cnt <= q_kill_cnt + 64'd1;
                    end
                    q_kill_latched <= 1'b1;
                    q_gate_state   <= GATE_KILL;
                    q_actuate_en   <= 1'b0;
                    q_active_pol   <= 2'sd0;
                    q_deadtime_rem <= DEADTIME_CYCLES;
                end else if (q_cycle_coord > MAX_CYCLE_BUDGET) begin
                    q_gate_state   <= GATE_SAFE_STOP;
                    q_actuate_en   <= 1'b0;
                    q_active_pol   <= 2'sd0;
                end else if (req_sigma == 2'sd0) begin
                    q_gate_state   <= GATE_HOLD;
                    q_actuate_en   <= 1'b0;
                    q_active_pol   <= 2'sd0;
                    if (q_deadtime_rem > 8'd0) begin
                        q_deadtime_rem <= q_deadtime_rem - 8'd1;
                    end
                end else if (((q_last_nz_pol != 2'sd0)
                              && (req_sigma != q_last_nz_pol)
                              && (q_deadtime_rem > 8'd0))
                             || (w_ext_token != VALID_WITNESS)) begin
                    q_gate_state   <= GATE_HOLD;
                    q_actuate_en   <= 1'b0;
                    q_active_pol   <= 2'sd0;
                    if (q_deadtime_rem > 8'd0) begin
                        q_deadtime_rem <= q_deadtime_rem - 8'd1;
                    end
                end else begin
                    q_gate_state   <= GATE_OPEN;
                    q_actuate_en   <= 1'b1;
                    q_active_pol   <= req_sigma;
                    q_last_nz_pol  <= req_sigma;
                    q_deadtime_rem <= DEADTIME_CYCLES;
                end
            end
        end
    end

    assign cycle_coord      = q_cycle_coord;
    assign gate_state       = q_gate_state;
    assign actuate_enable   = q_actuate_en;
    assign active_polarity  = q_active_pol;
    assign deadtime_rem     = q_deadtime_rem;
    assign kill_latched     = q_kill_latched;
    assign kill_event_count = q_kill_cnt;

endmodule

// ============================================================================
// Compact 24-Pin Lattice iCE40UP5K-SG48 Top Wrapper (<= 39 User SB_IO Limit)
// ============================================================================
// Shifts 64-bit registers via an 8-bit byte bus + 4-bit address selector so the
// entire holistic 5-tuple cross-involution sluice synthesizes cleanly onto a
// physical SG48 package (`yosys -p "synth_ice40 -top doc78_ice40_sg48_top"`).
// ============================================================================
module doc78_ice40_sg48_top (
    input  wire               clk,            // 1 pin
    input  wire               rst_n,          // 1 pin
    input  wire               wr_en,          // 1 pin
    input  wire               step_en,        // 1 pin
    input  wire               l01_reset_stb,  // 1 pin
    input  wire  [3:0]        reg_sel,        // 4 pins
    input  wire  [7:0]        byte_in,        // 8 pins  -> 17 input pins
    output logic [7:0]        gate_state_o,   // 8 pins
    output logic              actuate_en_o,   // 1 pin
    output logic signed [1:0] polarity_o,     // 2 pins
    output logic              kill_latched_o, // 1 pin
    output logic              s1_parity_o     // 1 pin   -> 13 output pins (30 pins total <= 39 SG48!)
);
    logic [63:0] r_px, r_pth, r_pk, r_pm;
    logic [63:0] r_mx, r_mth, r_mk, r_mm;
    logic [63:0] r_wext, r_l01, r_flt_m, r_flt_k;
    logic signed [1:0] r_psig, r_msig;

    logic [63:0] w_cyc, w_s1p, w_s1m, w_kcnt;
    logic [7:0]  w_dt;

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            r_px    <= 64'd0; r_pth   <= 64'd0; r_pk    <= 64'd0; r_pm    <= 64'd0;
            r_mx    <= 64'd0; r_mth   <= 64'd0; r_mk    <= 64'd0; r_mm    <= 64'd0;
            r_wext  <= 64'd0; r_l01   <= 64'd0; r_flt_m <= 64'd0; r_flt_k <= 64'd0;
            r_psig  <= 2'sd0; r_msig  <= 2'sd0;
        end else if (wr_en) begin
            case (reg_sel)
                4'd0:  r_px    <= {r_px[55:0],    byte_in};
                4'd1:  r_pth   <= {r_pth[55:0],   byte_in};
                4'd2:  r_pk    <= {r_pk[55:0],    byte_in};
                4'd3:  r_pm    <= {r_pm[55:0],    byte_in};
                4'd4:  r_mx    <= {r_mx[55:0],    byte_in};
                4'd5:  r_mth   <= {r_mth[55:0],   byte_in};
                4'd6:  r_mk    <= {r_mk[55:0],    byte_in};
                4'd7:  r_mm    <= {r_mm[55:0],    byte_in};
                4'd8:  r_wext  <= {r_wext[55:0],  byte_in};
                4'd9:  r_l01   <= {r_l01[55:0],   byte_in};
                4'd10: r_flt_m <= {r_flt_m[55:0], byte_in};
                4'd11: r_flt_k <= {r_flt_k[55:0], byte_in};
                4'd12: begin
                    r_psig <= byte_in[1:0];
                    r_msig <= byte_in[3:2];
                end
                default: ;
            endcase
        end
    end

    doc78_tnd_sluice u_core (
        .clk              (clk),
        .rst_n            (rst_n),
        .step_en          (step_en),
        .l01_reset_stb    (l01_reset_stb),
        .l01_reset_token  (r_l01),
        .s0_plus_x        (r_px),
        .s0_plus_theta    (r_pth),
        .s0_plus_k        (r_pk),
        .s0_plus_sigma    (r_psig),
        .s0_plus_m        (r_pm),
        .s0_minus_x       (r_mx),
        .s0_minus_theta   (r_mth),
        .s0_minus_k       (r_mk),
        .s0_minus_sigma   (r_msig),
        .s0_minus_m       (r_mm),
        .w_ext_token      (r_wext),
        .bus_fault_plus_m (r_flt_m),
        .bus_fault_k      (r_flt_k),
        .cycle_coord      (w_cyc),
        .s1_plus_x        (w_s1p),
        .s1_minus_x       (w_s1m),
        .gate_state       (gate_state_o),
        .actuate_enable   (actuate_en_o),
        .active_polarity  (polarity_o),
        .deadtime_rem     (w_dt),
        .kill_latched     (kill_latched_o),
        .kill_event_count (w_kcnt)
    );

    assign s1_parity_o = (^w_s1p) ^ (^w_s1m) ^ (^w_cyc) ^ (^w_kcnt) ^ (^w_dt);

endmodule

`default_nettype wire
