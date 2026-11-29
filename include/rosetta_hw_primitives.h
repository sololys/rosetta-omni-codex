#ifndef ROSETTA_HW_PRIMITIVES_H
#define ROSETTA_HW_PRIMITIVES_H

/*
 * Rosetta-OMNI-Codex v1.1 — Zero-Float Hardware Sluice Primitives (ISO C11)
 * =========================================================================
 * Six domain-agnostic, division-free integer primitives paired in XOR == 0
 * lockstep with rtl/rosetta_hw_primitives.sv and engines/rosetta_hw_primitives.py:
 *
 *   1. Exact Moreau Deadzone Split & Recovery:
 *      eps = eps_damped + eps_residue, eps_residue in [-C, +C] (0 extra sign bits).
 *   2. Non-Linear 64-Bit Palindromic Feistel Return-Bus Involution:
 *      F_K = tau_K1 o swap o tau_K2 o swap o tau_K1, F_K(F_K(s)) == s over copper.
 *   3. Discrete Clock-Coordinate & Settling Guard:
 *      incoming_n == expected_n, incoming_n < n_star, tau_R >= tau_hold.
 *   4. Non-Erasing 64x256-Bit Finite Boundary Ring Bank (16,384-bit ceiling):
 *      Saturates to monotone KILL (0 mV) without overwriting forensic history.
 *   5. Division-Free 8-Point Spectral Sluice (WHT8 + NTT8 over p = 65537):
 *      Exact roundtrip XOR == 0 and exact Parseval energy conservation.
 *   6. Canonical 64-Byte BIG_ENDIAN Wire Codec & FIPS 180-4 SHA-256 Five-Pillar Gate:
 *      Compiler-ABI-independent wire framing with 999/1000 cross-multiplied integrity.
 */

#include <stddef.h>
#include <stdint.h>
#include "rosetta_omni_codex.h"
#include "sha256_ledger.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BOUNDARY_FRAME_BYTES 32U
#define BOUNDARY_FRAME_BITS  256U
#define BOUNDARY_RING_SLOTS  64U
#define BOUNDARY_MAX_BITS    16384U

#define WHT8_MAX_TIME_MAG    67108864LL   /* 2^26: guarantees 8*x^2 and Parseval never wrap 64b */
#define WHT8_MAX_FREQ_MAG    536870912LL  /* 2^29: 8 * WHT8_MAX_TIME_MAG */

#define WORM_RESIDUE_MAX_5B  15

#define NTT65537_MOD         65537U
#define NTT65537_N           8U
#define NTT65537_INV_N8      57345U /* 8 * 57345 == 7 * 65537 + 1 */

#define PILLAR_I_GATE_EVAL     1U
#define PILLAR_II_LEDGER_COMMIT 2U
#define PILLAR_III_TOPO_VERIFY  3U
#define PILLAR_IV_OT_INTERLOCK  4U
#define PILLAR_V_SWARM_COORD    5U

#define INTEGRITY_MIN_NUM 999U
#define INTEGRITY_EXACT_DEN 1000U

/* 1. Exact Moreau orthogonal deadzone split & lossless reconstruction */
void rosetta_moreau_split3d(
    const int32_t eps_raw[3],
    int32_t care_c,
    int32_t eps_damped_out[3],
    int32_t eps_residue_out[3]
);

void rosetta_moreau_reconstruct3d(
    const int32_t phi_c[3],
    const int32_t xi[3],
    const int32_t u_act[3],
    const int32_t eps_damped[3],
    const int32_t eps_residue[3],
    int32_t eps_raw_rec_out[3],
    int32_t x_pre_rec_out[3]
);

/* 2. Palindromic 64-bit non-linear Feistel involution & return-bus check */
uint64_t rosetta_feistel64_involution(uint64_t word, uint32_t key32);

uint64_t rosetta_feistel64_return_bus_xor(
    uint64_t orig_word,
    uint64_t rx_bus_word,
    uint32_t rx_key32
);

/* 3. Discrete clock-coordinate & settling guard */
typedef struct {
    uint64_t expected_n;
    uint64_t n_star_limit;
    uint16_t tau_hold_min;
    uint16_t hold_cnt;
    uint8_t  coord_fault_latched;
    uint8_t  initialized;
} rosetta_clock_guard_t;

typedef struct {
    uint64_t current_n;
    uint16_t hold_cnt;
    uint8_t  coord_fault;
    uint8_t  hold_violation;
    uint8_t  window_expired;
    uint8_t  cycle_window_ok;
} rosetta_clock_guard_out_t;

void rosetta_clock_guard_init(
    rosetta_clock_guard_t *cg,
    uint64_t start_n,
    uint64_t n_star_limit,
    uint16_t tau_hold_min
);

void rosetta_clock_guard_step(
    rosetta_clock_guard_t *cg,
    uint64_t incoming_n,
    uint8_t candidate_valid,
    uint8_t candidate_changed,
    uint8_t commit_attempt,
    rosetta_clock_guard_out_t *out
);

/* 4. Non-erasing 64x256-bit finite boundary ring bank */
typedef struct {
    uint8_t bytes[BOUNDARY_FRAME_BYTES];
} rosetta_worm_frame256_t;

typedef struct {
    rosetta_worm_frame256_t slots[BOUNDARY_RING_SLOTS];
    uint8_t  wr_ptr;
    uint8_t  rd_ptr;
    uint8_t  used_slots;
    uint8_t  monotone_or_fuse;
    uint8_t  verdict;
    uint16_t rail_mv;
    uint32_t bits_used;
    uint64_t total_committed_ever;
    uint64_t total_archived_ever;
    uint64_t chain_tag64;
} rosetta_boundary_ring_t;

void rosetta_pack_worm_frame256(
    const int32_t eps_residue[3],
    uint8_t verdict,
    uint8_t monotone_fuse,
    uint8_t epoch_low,
    uint64_t cycle_n,
    uint32_t tau_return,
    uint64_t l01_seal,
    uint64_t prev_chain_tag64,
    rosetta_worm_frame256_t *out_frame,
    uint64_t *new_chain_tag64_out
);

void rosetta_boundary_ring_init(rosetta_boundary_ring_t *bank);

uint8_t rosetta_boundary_ring_step(
    rosetta_boundary_ring_t *bank,
    uint8_t commit_req,
    uint8_t zero_residual_ok,
    uint8_t trinity_xor_ok,
    uint8_t anomaly_trap_req,
    uint8_t l01_drain_ack,
    uint8_t l01_reset_fuse,
    uint64_t l01_seal,
    uint64_t cycle_n,
    uint32_t tau_return,
    uint8_t epoch_low,
    const int32_t eps_residue[3]
);

/* 5. Division-free WHT8 & NTT8 over Fermat prime p = 65537 */
void rosetta_wht8_forward(const int32_t in_vec[8], int64_t out_vec[8]);
int  rosetta_wht8_roundtrip_and_parseval(
    const int32_t in_vec[8],
    const int64_t rx_freq_vec[8]
);

uint32_t rosetta_mod65537_reduce(uint32_t x);
uint32_t rosetta_mod65537_mul(uint32_t a, uint32_t b);
void rosetta_ntt8_65537_forward(const uint32_t in_vec[8], uint32_t freq_out[8]);
void rosetta_ntt8_65537_inverse(const uint32_t freq_in[8], uint32_t time_out[8]);
int  rosetta_ntt8_65537_verify_parseval(const uint32_t in_vec[8], const uint32_t freq_vec[8]);

/* 6. Canonical 64-byte BIG_ENDIAN wire codec & SHA-256 five-pillar gate */
typedef struct {
    uint64_t cycle_n;
    uint64_t n_star_limit;
    uint64_t state_word;
    uint64_t rx_loopback_word;
    uint32_t feistel_key32;
    uint32_t integrity_num;
    uint32_t integrity_den;
    uint16_t requested_mv;
    uint8_t  pillar_id;
    uint8_t  is_pressure;
    uint8_t  ambiguity_flag;
    uint8_t  swarm_conflict;
    uint8_t  l01_warrant_ok;
    uint8_t  hw_readback_ok;
    uint64_t l01_seal_tag;
} rosetta_wire_req_t;

typedef struct {
    uint8_t  verdict;
    uint8_t  monotone_kill_fuse;
    uint8_t  trap_latch;
    uint16_t output_mv;
    uint64_t expected_n;
    uint8_t  chain_sha256[32];
} rosetta_wire_gate_t;

void rosetta_pack_canonical_wire64(
    const rosetta_wire_req_t *req,
    const uint8_t prev_sha256[32],
    uint8_t verdict,
    uint8_t out_bytes[64]
);

void rosetta_wire_gate_init(rosetta_wire_gate_t *sys);
uint8_t rosetta_wire_gate_dispatch(rosetta_wire_gate_t *sys, const rosetta_wire_req_t *req);
int rosetta_wire_gate_l01_recover(
    rosetta_wire_gate_t *sys,
    uint64_t l01_token,
    uint8_t clear_trap,
    uint8_t reset_kill
);

#ifdef __cplusplus
}
#endif

#endif /* ROSETTA_HW_PRIMITIVES_H */
