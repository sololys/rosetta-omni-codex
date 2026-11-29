#ifndef DOC78_TND_SLUICE_H
#define DOC78_TND_SLUICE_H

/*
 * Rosetta-OMNI-Codex v1.2 — Document 78 Holistic 5-Tuple Cross-Involution
 * & Galvanic Deadtime Consequence Sluice (ISO C11, 0 FPU, 0 Multipliers)
 * =======================================================================
 * Paired in cycle-accurate XOR == 0 lockstep with:
 *   - rtl/doc78_tnd_sluice.sv (IEEE 1800-2012 + iCE40UP5K-SG48 24-pin top)
 *   - engines/doc78_tnd_sluice.py (Python 3.10+ stdlib reference model)
 *
 * Enforces:
 *   1. Full 5-tuple reversible state s_rev = (x, theta, k_rule, sigma, m_mem)
 *      over counter-propagating product space S = (s_plus, s_minus).
 *   2. Exact LIFO antiautomorphism F_-(F_+(s)) == s and cross-involution
 *      I(a, b) = (F_-(b), F_+(a)) satisfying I(I(S)) == S across copper return bus.
 *   3. Invariant rule kernel dK == 0, antiparallel chirality sigma_+ + sigma_- == 0,
 *      and strict ternary chirality domain sigma in {-1, 0, +1} (fencing 2'sb10 == -2).
 *   4. Sticky DOC78_GATE_KILL (0x00) requiring explicit Level-01 token at sigma == 0.
 *   5. Galvanic deadtime (+U -> 0 [DEADTIME_CYCLES] -> -U) preventing shoot-through
 *      with zero 1-cycle bypass and zero witness-wait deadlock.
 *   6. Dignified budget rest DOC78_GATE_SAFE_STOP (0x3C) on saturating cycle_coord.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DOC78_DEFAULT_SALT      0x243F6A8885A308D3ULL
#define DOC78_VALID_WITNESS     0xCAFEBABE1337D00DULL
#define DOC78_L01_RESET_TOKEN   0x5249534F525F4C31ULL /* "RISOR_L1" */

#define DOC78_RAIL_MV_REST      0U
#define DOC78_RAIL_MV_OPEN      5000U

/* Canonical Hamming-separated (d_H >= 4) exit quartet from HOLD */
typedef enum {
    DOC78_GATE_KILL      = 0x00U, /* Hard breach or shoot-through (sticky, 0 mV) */
    DOC78_GATE_SAFE_STOP = 0x3CU, /* Cycle budget reached without fault (0 mV)   */
    DOC78_GATE_HOLD      = 0x5AU, /* Reversible chamber / deadtime / no W_ext    */
    DOC78_GATE_OPEN      = 0xA5U  /* Authorized actuation (5000 mV)              */
} doc78_gate_state_t;

/* Ternary galvanic chirality (-2 and out-of-range values are illegal poison) */
typedef enum {
    DOC78_CHIRALITY_CATHODIC = -1,
    DOC78_CHIRALITY_HOLD     =  0,
    DOC78_CHIRALITY_ANODIC   =  1
} doc78_chirality_t;

/* Definition 1: Holistic 5-tuple s_rev = (x, theta, K, sigma, m) */
typedef struct {
    uint64_t x;
    uint64_t theta;
    uint64_t k_rule;
    int32_t  sigma;
    uint64_t m_mem;
} doc78_s_rev_t;

/* Counter-propagating product state S = (s_plus, s_minus) */
typedef struct {
    doc78_s_rev_t plus;
    doc78_s_rev_t minus;
} doc78_product_state_t;

/* 256-bit multiplication-free ARX-Sponge canonical digest */
typedef struct {
    uint64_t h[4];
} doc78_hash256_t;

/* Sequential cycle-accurate sluice state (bit-exact twin of doc78_tnd_sluice.sv) */
typedef struct {
    uint64_t protocol_salt;
    uint64_t valid_witness;
    uint64_t max_cycle_budget;
    uint8_t  deadtime_cycles;

    uint64_t cycle_coord;
    uint8_t  kill_latched;
    uint8_t  gate_state;
    uint8_t  actuate_enable;
    int8_t   active_polarity;
    int8_t   last_nonzero_polarity;
    uint8_t  deadtime_rem;
    uint64_t kill_event_count;
} doc78_sluice_state_t;

/* Per-cycle input bundle including return-bus fault injection wires */
typedef struct {
    doc78_product_state_t s0;
    uint64_t w_ext_token;
    uint64_t bus_fault_plus_m;
    uint64_t bus_fault_k;
    uint8_t  l01_reset_stb;
    uint64_t l01_reset_token;
} doc78_step_in_t;

/* Per-cycle deterministic output bundle */
typedef struct {
    uint64_t cycle_coord;
    uint64_t s1_plus_x;
    uint64_t s1_minus_x;
    uint8_t  gate_state;
    uint8_t  actuate_enable;
    int8_t   active_polarity;
    uint8_t  deadtime_rem;
    uint8_t  kill_latched;
    uint64_t kill_event_count;
} doc78_step_out_t;

uint64_t doc78_arx_mix(uint64_t a, uint64_t b);
doc78_hash256_t doc78_hash_s_rev(const doc78_s_rev_t *s);
uint64_t doc78_hash_xor_diff(doc78_hash256_t a, doc78_hash256_t b);

doc78_s_rev_t doc78_op_f_plus(doc78_s_rev_t s, uint64_t salt);
doc78_s_rev_t doc78_op_f_minus(doc78_s_rev_t s, uint64_t salt);
doc78_product_state_t doc78_cross_involution(doc78_product_state_t s, uint64_t salt);

void doc78_sluice_init(
    doc78_sluice_state_t *st,
    uint64_t protocol_salt,
    uint64_t valid_witness,
    uint64_t max_cycle_budget,
    uint8_t deadtime_cycles
);

void doc78_sluice_step(
    doc78_sluice_state_t *st,
    const doc78_step_in_t *in,
    doc78_step_out_t *out
);

#ifdef __cplusplus
}
#endif

#endif /* DOC78_TND_SLUICE_H */
