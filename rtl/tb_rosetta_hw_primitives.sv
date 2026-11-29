// ============================================================================
// tb_rosetta_hw_primitives.sv — SystemVerilog Testbench for v1.1 HW Primitives
// ============================================================================

`timescale 1ns/1ps

module tb_rosetta_hw_primitives;

    logic clk;
    logic rst_n;

    initial begin
        clk = 1'b0;
        forever #5 clk = ~clk;
    end

    // 1. Moreau split/recover signals
    logic signed [31:0] m_eps0, m_eps1, m_eps2, m_c;
    logic signed [31:0] m_x0, m_x1, m_x2, m_xi0, m_xi1, m_xi2, m_u0, m_u1, m_u2;
    logic signed [31:0] m_d0, m_d1, m_d2, m_r0, m_r1, m_r2;
    logic signed [31:0] m_p0, m_p1, m_p2, m_er0, m_er1, m_er2, m_xr0, m_xr1, m_xr2;

    moreau_split_recover_3d u_moreau (
        .eps_raw_0(m_eps0), .eps_raw_1(m_eps1), .eps_raw_2(m_eps2), .care_c(m_c),
        .x_pre_0(m_x0), .x_pre_1(m_x1), .x_pre_2(m_x2),
        .xi_0(m_xi0), .xi_1(m_xi1), .xi_2(m_xi2),
        .u_0(m_u0), .u_1(m_u1), .u_2(m_u2),
        .eps_damped_0(m_d0), .eps_damped_1(m_d1), .eps_damped_2(m_d2),
        .eps_residue_0(m_r0), .eps_residue_1(m_r1), .eps_residue_2(m_r2),
        .phi_c_0(m_p0), .phi_c_1(m_p1), .phi_c_2(m_p2),
        .eps_rec_0(m_er0), .eps_rec_1(m_er1), .eps_rec_2(m_er2),
        .x_rec_0(m_xr0), .x_rec_1(m_xr1), .x_rec_2(m_xr2)
    );

    // 2. Feistel64 return-bus sluice
    logic [63:0] f_orig, f_fault, f_tx, f_rec, f_xor;
    logic [31:0] f_tk, f_rk;
    logic        f_ok;

    feistel64_return_sluice u_feistel (
        .orig_word(f_orig), .tx_key32(f_tk),
        .bus_fault_xor(f_fault), .rx_key32(f_rk),
        .tx_bus_word(f_tx), .recovered_word(f_rec),
        .return_xor_diff(f_xor), .trinity_xor_ok(f_ok)
    );

    // 3. Clock coordinate guard
    logic        cg_en, cg_val, cg_chg, cg_att;
    logic [63:0] cg_in_n, cg_cur_n;
    logic [15:0] cg_hcnt;
    logic        cg_cfault, cg_hviol, cg_wexp, cg_wok;

    clock_coordinate_guard #(
        .START_N(64'd10)
    ) u_cguard (
        .clk(clk), .rst_n(rst_n), .step_en(cg_en),
        .incoming_n(cg_in_n),
        .n_star_limit(64'd14), .tau_hold_min(16'd2),
        .candidate_valid(cg_val), .candidate_changed(cg_chg),
        .commit_attempt(cg_att),
        .current_n(cg_cur_n), .hold_cnt(cg_hcnt),
        .coord_fault(cg_cfault), .hold_violation(cg_hviol),
        .window_expired(cg_wexp), .cycle_window_ok(cg_wok)
    );

    // 4. Finite boundary ring bank
    logic         br_en, br_creq, br_zres, br_txor, br_trap, br_drain, br_rfuse;
    logic [63:0]  br_seal;
    logic [255:0] br_frame;
    logic [7:0]   br_verdict;
    logic [15:0]  br_mv;
    logic [6:0]   br_used;
    logic         br_fuse;
    logic [63:0]  br_comm_ever, br_arch_ever;

    finite_boundary_ring64 u_bring (
        .clk(clk), .rst_n(rst_n), .step_en(br_en),
        .commit_req(br_creq), .zero_residual_ok(br_zres),
        .trinity_xor_ok(br_txor), .anomaly_trap_req(br_trap),
        .l01_drain_ack(br_drain), .l01_reset_fuse(br_rfuse),
        .l01_seal(br_seal), .frame_in(br_frame),
        .verdict(br_verdict), .rail_mv(br_mv),
        .used_slots(br_used), .monotone_or_fuse(br_fuse),
        .total_committed_ever(br_comm_ever),
        .total_archived_ever(br_arch_ever)
    );

    // 5A. WHT8 spectral sluice
    logic signed [31:0] w_x0, w_x1, w_x2, w_x3, w_x4, w_x5, w_x6, w_x7;
    logic signed [63:0] w_flt;
    logic signed [63:0] w_f0, w_f1, w_f2, w_f3, w_f4, w_f5, w_f6, w_f7;
    logic               w_ok;

    wht8_spectral_sluice u_wht8 (
        .x0(w_x0), .x1(w_x1), .x2(w_x2), .x3(w_x3),
        .x4(w_x4), .x5(w_x5), .x6(w_x6), .x7(w_x7),
        .fault_f0(w_flt),
        .f0(w_f0), .f1(w_f1), .f2(w_f2), .f3(w_f3),
        .f4(w_f4), .f5(w_f5), .f6(w_f6), .f7(w_f7),
        .roundtrip_and_parseval_ok(w_ok)
    );

    // 5B. NTT8 sluice mod 65537
    logic        n_val_in, n_inv;
    logic [16:0] n_i0, n_i1, n_i2, n_i3, n_i4, n_i5, n_i6, n_i7;
    logic        n_val_out;
    logic [16:0] n_o0, n_o1, n_o2, n_o3, n_o4, n_o5, n_o6, n_o7;

    ntt8_sluice_65537 u_ntt8 (
        .clk(clk), .rst_n(rst_n), .valid_in(n_val_in), .inv_mode(n_inv),
        .in0(n_i0), .in1(n_i1), .in2(n_i2), .in3(n_i3),
        .in4(n_i4), .in5(n_i5), .in6(n_i6), .in7(n_i7),
        .valid_out(n_val_out),
        .out0(n_o0), .out1(n_o1), .out2(n_o2), .out3(n_o3),
        .out4(n_o4), .out5(n_o5), .out6(n_o6), .out7(n_o7)
    );

    int k;

    initial begin
        rst_n    = 1'b0;
        cg_en    = 1'b0; cg_val = 1'b0; cg_chg = 1'b0; cg_att = 1'b0; cg_in_n = 64'd0;
        br_en    = 1'b0; br_creq = 1'b0; br_zres = 1'b0; br_txor = 1'b0;
        br_trap  = 1'b0; br_drain = 1'b0; br_rfuse = 1'b0; br_seal = 64'd0; br_frame = 256'd0;
        n_val_in = 1'b0; n_inv = 1'b0;
        n_i0 = 17'd0; n_i1 = 17'd0; n_i2 = 17'd0; n_i3 = 17'd0;
        n_i4 = 17'd0; n_i5 = 17'd0; n_i6 = 17'd0; n_i7 = 17'd0;

        m_eps0 = 32'sd3;  m_eps1 = -32'sd12; m_eps2 = 32'sd5; m_c = 32'sd5;
        m_x0   = 32'sd40; m_x1   = -32'sd15; m_x2   = 32'sd7;
        m_xi0  = 32'sd10; m_xi1  = 32'sd5;   m_xi2  = -32'sd2;
        m_u0   = -32'sd4; m_u1   = 32'sd3;   m_u2   = 32'sd1;

        f_orig  = 64'hCAFE_BABE_DEAD_BEEF;
        f_tk    = 32'h1357_9BDF;
        f_rk    = 32'h1357_9BDF;
        f_fault = 64'd0;

        w_x0 = 32'sd12; w_x1 = -32'sd5; w_x2 = 32'sd0;   w_x3 = 32'sd33;
        w_x4 = -32'sd19; w_x5 = 32'sd8; w_x6 = 32'sd101; w_x7 = -32'sd42;
        w_flt = 64'sd0;

        @(posedge clk); #1;
        rst_n = 1'b1;
        @(posedge clk); #1;

        // 1. Moreau check (including inside-deadzone eps=+3, C=5 -> d=0, r=3, rec=3!)
        $display(
            "HWVEC tag=MOREAU d=%0d,%0d,%0d r=%0d,%0d,%0d er=%0d,%0d,%0d xr=%0d,%0d,%0d",
            m_d0, m_d1, m_d2, m_r0, m_r1, m_r2, m_er0, m_er1, m_er2, m_xr0, m_xr1, m_xr2
        );
        if ((m_er0 !== m_eps0) || (m_er1 !== m_eps1) || (m_er2 !== m_eps2)
            || (m_xr0 !== m_x0) || (m_xr1 !== m_x1) || (m_xr2 !== m_x2)) $fatal(1);

        // 2. Feistel64 clean, copper bit-flip, & key mismatch
        #1;
        $display("HWVEC tag=FEISTEL_CLEAN tx=0x%016x xor=0x%016x ok=%0d", f_tx, f_xor, f_ok);
        if (!f_ok || (f_tx == f_orig)) $fatal(1);

        f_fault = 64'h0000_0000_0000_0001; #1;
        $display("HWVEC tag=FEISTEL_WIRE_FLIP ok=%0d", f_ok);
        if (f_ok) $fatal(1);

        f_fault = 64'd0; f_rk = 32'h1357_9BDE; #1;
        $display("HWVEC tag=FEISTEL_KEY_DRIFT ok=%0d", f_ok);
        if (f_ok) $fatal(1);

        // 3. Clock coordinate guard: premature commit -> TRAP, settled -> OK, expired -> WEXP, jump -> FAULT
        cg_en = 1'b1;
        cg_in_n = 64'd10; cg_val = 1'b1; cg_chg = 1'b0; cg_att = 1'b1;
        @(posedge clk); #1;
        $display("HWVEC tag=CG_STEP1 hcnt=%0d cf=%0d hv=%0d we=%0d ok=%0d", cg_hcnt, cg_cfault, cg_hviol, cg_wexp, cg_wok);
        if (!cg_hviol || cg_wok) $fatal(1);

        cg_in_n = 64'd11; cg_att = 1'b1;
        @(posedge clk); #1;
        $display("HWVEC tag=CG_STEP2 hcnt=%0d cf=%0d hv=%0d we=%0d ok=%0d", cg_hcnt, cg_cfault, cg_hviol, cg_wexp, cg_wok);
        if (cg_hviol || !cg_wok) $fatal(1);

        cg_in_n = 64'd12; cg_chg = 1'b1; cg_att = 1'b0;
        @(posedge clk); #1;
        $display("HWVEC tag=CG_STEP3 hcnt=%0d cf=%0d hv=%0d we=%0d ok=%0d", cg_hcnt, cg_cfault, cg_hviol, cg_wexp, cg_wok);

        cg_in_n = 64'd13; cg_chg = 1'b0;
        @(posedge clk); #1;
        cg_in_n = 64'd14;
        @(posedge clk); #1;
        $display("HWVEC tag=CG_STEP5 hcnt=%0d cf=%0d hv=%0d we=%0d ok=%0d", cg_hcnt, cg_cfault, cg_hviol, cg_wexp, cg_wok);
        if (!cg_wexp || cg_wok) $fatal(1);

        cg_in_n = 64'd99;
        @(posedge clk); #1;
        $display("HWVEC tag=CG_JUMP cf=%0d ok=%0d", cg_cfault, cg_wok);
        if (!cg_cfault) $fatal(1);
        cg_en = 1'b0;

        // 4. Finite boundary ring: fill 64 slots -> 65th saturates to KILL -> L01 drain 1 + reset -> HOLD
        br_en = 1'b1; br_creq = 1'b1; br_zres = 1'b1; br_txor = 1'b1;
        br_seal = 64'h5249_534F_525F_4C31;
        for (k = 0; k < 64; k = k + 1) begin
            br_frame = {224'd0, k};
            @(posedge clk); #1;
            if (br_verdict !== 8'hA5) $fatal(1);
        end
        $display("HWVEC tag=RING_FULL64 v=0x%02x mv=%0d used=%0d fuse=%0d comm=%0d arch=%0d",
                 br_verdict, br_mv, br_used, br_fuse, br_comm_ever, br_arch_ever);

        // 65th commit hits 16,384-bit ceiling -> KILL (0 mV) without overwriting
        @(posedge clk); #1;
        $display("HWVEC tag=RING_SAT_KILL v=0x%02x mv=%0d used=%0d fuse=%0d comm=%0d arch=%0d",
                 br_verdict, br_mv, br_used, br_fuse, br_comm_ever, br_arch_ever);
        if ((br_verdict !== 8'h00) || !br_fuse || (br_used !== 7'd64)) $fatal(1);

        // Drain 1 slot and reset fuse with L01 token -> HOLD (0 mV), comm=64, arch=1 preserved!
        br_creq = 1'b0; br_drain = 1'b1; br_rfuse = 1'b1;
        @(posedge clk); #1;
        $display("HWVEC tag=RING_L01_DRAIN_RECOVER v=0x%02x mv=%0d used=%0d fuse=%0d comm=%0d arch=%0d",
                 br_verdict, br_mv, br_used, br_fuse, br_comm_ever, br_arch_ever);
        if ((br_verdict !== 8'h5A) || br_fuse || (br_used !== 7'd63) || (br_comm_ever !== 64'd64) || (br_arch_ever !== 64'd1)) $fatal(1);
        br_en = 1'b0;

        // 5A. WHT8 check
        #1;
        $display("HWVEC tag=WHT8_CLEAN f=%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d ok=%0d",
                 w_f0, w_f1, w_f2, w_f3, w_f4, w_f5, w_f6, w_f7, w_ok);
        if (!w_ok) $fatal(1);
        w_flt = 64'sd1; #1;
        $display("HWVEC tag=WHT8_TAMPER ok=%0d", w_ok);
        if (w_ok) $fatal(1);

        // 5B. NTT8 -> INTT8 mod 65537 (with edge value 65536 = -1 mod 65537)
        n_val_in = 1'b1; n_inv = 1'b0;
        n_i0 = 17'd0;     n_i1 = 17'd1;     n_i2 = 17'd42;    n_i3 = 17'd1024;
        n_i4 = 17'd32768; n_i5 = 17'd65535; n_i6 = 17'd65536; n_i7 = 17'd17;
        @(posedge clk); #1;
        $display("HWVEC tag=NTT8_FWD f=%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d",
                 n_o0, n_o1, n_o2, n_o3, n_o4, n_o5, n_o6, n_o7);

        n_inv = 1'b1;
        n_i0 = n_o0; n_i1 = n_o1; n_i2 = n_o2; n_i3 = n_o3;
        n_i4 = n_o4; n_i5 = n_o5; n_i6 = n_o6; n_i7 = n_o7;
        @(posedge clk); #1;
        $display("HWVEC tag=NTT8_INV t=%0d,%0d,%0d,%0d,%0d,%0d,%0d,%0d",
                 n_o0, n_o1, n_o2, n_o3, n_o4, n_o5, n_o6, n_o7);
        if ((n_o0 !== 17'd0) || (n_o1 !== 17'd1) || (n_o2 !== 17'd42) || (n_o3 !== 17'd1024)
            || (n_o4 !== 17'd32768) || (n_o5 !== 17'd65535) || (n_o6 !== 17'd65536) || (n_o7 !== 17'd17)) $fatal(1);

        $display("[HW_RTL_PASS] All v1.1 SystemVerilog hardware primitives verified.");
        $finish(0);
    end

endmodule
