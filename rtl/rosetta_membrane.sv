// ============================================================================
// rosetta_membrane.sv — Synthesizable IEEE 1800-2012 Rosetta Isometric Membrane
// ============================================================================
// Constitutional boundary:
//   PHYSICAL_AUTHORITY == 0, COMMIT_AUTHORITY == 0.
//   Notice the port list: zero rail_mv output, zero commit enable output.
//   Rosetta names and verifies isometric transitions up to STAGE_VIABILITY (3),
//   delivering a pure unforged digest to the downstream E-TOR / OMNI sluice.
// ============================================================================

`timescale 1ns/1ps

module rosetta_membrane (
    input  logic [2:0]  curr_stage,
    input  logic [2:0]  op_kind,
    input  logic [2:0]  target_stage,
    input  logic [1:0]  claimed_domain,
    input  logic        binds_obligation,
    input  logic        requested_enable,

    input  logic [31:0] symbol_id_l1,
    input  logic [31:0] symbol_id_l2,
    input  logic [63:0] object_digest_l1,
    input  logic [63:0] object_digest_l2,

    input  logic [63:0] digest_symbol,
    input  logic [63:0] digest_control,
    input  logic [63:0] digest_silicon,
    input  logic [63:0] digest_witness,
    input  logic [63:0] digest_ui,

    input  logic [63:0] metric_pain_femto,
    input  logic [63:0] delta_s_irreversible_rj,

    output logic        rosetta_ready,
    output logic [2:0]  next_stage_rosetta,
    output logic [31:0] fault_mask_rosetta,
    output logic [63:0] canonical_digest
);

    localparam logic ROSETTA_PHYSICAL_AUTHORITY = 1'b0;
    localparam logic ROSETTA_COMMIT_AUTHORITY   = 1'b0;

    localparam logic [2:0] STAGE_RAW       = 3'd0;
    localparam logic [2:0] STAGE_ESTIMATE  = 3'd1;
    localparam logic [2:0] STAGE_STRUCT    = 3'd2;
    localparam logic [2:0] STAGE_VIABILITY = 3'd3;
    localparam logic [2:0] STAGE_COMMITTED = 3'd4;

    localparam logic [1:0] DOM_D1_REVERSIBLE = 2'd1;

    localparam logic [2:0] OP_ROSETTA_STEP       = 3'd0;
    localparam logic [2:0] OP_ETOR_COMMIT        = 3'd1;
    localparam logic [2:0] OP_FORWARD_COMPENSATE = 3'd4;

    localparam logic [63:0] ROSETTA2_MAX_PAIN_FEMTO = 64'd1000;

    localparam logic [31:0] FAULT_ROSETTA_5PLANE_DIVERGENCE = 32'h0000_0008;
    localparam logic [31:0] FAULT_ANTI_ROSETTA_DRIFT        = 32'h0000_0010;
    localparam logic [31:0] FAULT_ROSETTA2_METRIC_PAIN      = 32'h0000_0020;
    localparam logic [31:0] FAULT_ANTI_REVARIANCE_DARK_PAT  = 32'h0000_0040;
    localparam logic [31:0] FAULT_ANTI_ENGINE_STAGE_SKIP    = 32'h0000_0100;
    localparam logic [31:0] FAULT_ANTI_ETOR_AUTH_COLLAPSE   = 32'h0000_0200;
    localparam logic [31:0] FAULT_MASK_KILL_ALL             = 32'h0000_FFFF;

    localparam logic [31:0] HOLD_ROSETTA_LADDER_CLIMBING     = 32'h0002_0000;
    localparam logic [31:0] HOLD_ROSETTA_NO_COMMIT_AUTHORITY = 32'h0004_0000;

    logic [63:0] plane_xor;
    logic [31:0] faults;
    logic [2:0]  nstage;
    logic        rdy;

    always_comb begin
        faults = 32'd0;
        nstage = curr_stage;
        rdy    = 1'b0;

        plane_xor = (digest_symbol ^ digest_control)
                  | (digest_control ^ digest_silicon)
                  | (digest_silicon ^ digest_witness)
                  | (digest_witness ^ digest_ui);

        if ((plane_xor != 64'd0) || (digest_control == 64'd0)) begin
            faults = faults | FAULT_ROSETTA_5PLANE_DIVERGENCE;
        end

        if ((symbol_id_l1 != symbol_id_l2)
            || (object_digest_l1 != object_digest_l2)
            || (object_digest_l1 != digest_symbol)) begin
            faults = faults | FAULT_ANTI_ROSETTA_DRIFT;
        end

        if (metric_pain_femto > ROSETTA2_MAX_PAIN_FEMTO) begin
            faults = faults | FAULT_ROSETTA2_METRIC_PAIN;
        end

        if ((claimed_domain <= DOM_D1_REVERSIBLE)
            && ((delta_s_irreversible_rj > 64'd0) || binds_obligation)) begin
            faults = faults | FAULT_ANTI_REVARIANCE_DARK_PAT;
        end

        if (op_kind == OP_ROSETTA_STEP) begin
            if (requested_enable) begin
                faults = faults | FAULT_ANTI_ETOR_AUTH_COLLAPSE;
            end
            if ((target_stage == STAGE_COMMITTED) && (curr_stage == STAGE_VIABILITY)) begin
                faults = faults | HOLD_ROSETTA_NO_COMMIT_AUTHORITY;
                nstage = STAGE_VIABILITY;
                rdy    = 1'b1;
            end else if ((curr_stage >= STAGE_VIABILITY)
                         || (target_stage != (curr_stage + 3'd1))
                         || (target_stage > STAGE_VIABILITY)) begin
                faults = faults | FAULT_ANTI_ENGINE_STAGE_SKIP;
            end else if ((faults & FAULT_MASK_KILL_ALL) == 32'd0) begin
                nstage = target_stage;
                faults = faults | HOLD_ROSETTA_LADDER_CLIMBING;
                rdy    = (nstage == STAGE_VIABILITY) ? 1'b1 : 1'b0;
            end
        end else if (op_kind == OP_ETOR_COMMIT) begin
            if ((curr_stage != STAGE_VIABILITY) || (target_stage != STAGE_COMMITTED)) begin
                faults = faults | FAULT_ANTI_ENGINE_STAGE_SKIP;
            end else if ((faults & FAULT_MASK_KILL_ALL) == 32'd0) begin
                rdy = 1'b1;
            end
        end else if (op_kind == OP_FORWARD_COMPENSATE) begin
            if ((curr_stage != STAGE_COMMITTED) || (target_stage != STAGE_COMMITTED)) begin
                faults = faults | FAULT_ANTI_ENGINE_STAGE_SKIP;
            end else if ((faults & FAULT_MASK_KILL_ALL) == 32'd0) begin
                rdy = 1'b1;
            end
        end

        rosetta_ready      = (((faults & FAULT_MASK_KILL_ALL) == 32'd0) && (ROSETTA_COMMIT_AUTHORITY == 1'b0)) ? rdy : 1'b0;
        next_stage_rosetta = nstage;
        fault_mask_rosetta = faults;
        canonical_digest   = (((faults & FAULT_MASK_KILL_ALL) == 32'd0) && (ROSETTA_PHYSICAL_AUTHORITY == 1'b0)) ? digest_control : 64'd0;
    end

endmodule
