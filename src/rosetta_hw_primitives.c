/*
 * Rosetta-OMNI-Codex v1.1 — Zero-Float Hardware Sluice Primitives (ISO C11)
 * =========================================================================
 */

#include "rosetta_hw_primitives.h"

#include <string.h>

static const uint8_t BITREV8_LUT[8] = {0U, 4U, 2U, 6U, 1U, 5U, 3U, 7U};
static const uint16_t NTT8_OMEGA_FWD[4] = {1U, 16U, 256U, 4096U};
static const uint16_t NTT8_OMEGA_INV[4] = {1U, 61441U, 65281U, 65521U};

#define L01_CANONICAL_TOKEN 0x5249534F525F4C31ULL /* "RISOR_L1" */

static void write_be16(uint8_t *dst, uint16_t v) {
    dst[0] = (uint8_t)(v >> 8U);
    dst[1] = (uint8_t)(v & 0xFFU);
}

static void write_be32(uint8_t *dst, uint32_t v) {
    dst[0] = (uint8_t)(v >> 24U);
    dst[1] = (uint8_t)((v >> 16U) & 0xFFU);
    dst[2] = (uint8_t)((v >> 8U) & 0xFFU);
    dst[3] = (uint8_t)(v & 0xFFU);
}

static void write_be64(uint8_t *dst, uint64_t v) {
    dst[0] = (uint8_t)(v >> 56U);
    dst[1] = (uint8_t)((v >> 48U) & 0xFFU);
    dst[2] = (uint8_t)((v >> 40U) & 0xFFU);
    dst[3] = (uint8_t)((v >> 32U) & 0xFFU);
    dst[4] = (uint8_t)((v >> 24U) & 0xFFU);
    dst[5] = (uint8_t)((v >> 16U) & 0xFFU);
    dst[6] = (uint8_t)((v >> 8U) & 0xFFU);
    dst[7] = (uint8_t)(v & 0xFFU);
}

static uint64_t read_be64(const uint8_t *src) {
    return ((uint64_t)src[0] << 56U)
         | ((uint64_t)src[1] << 48U)
         | ((uint64_t)src[2] << 40U)
         | ((uint64_t)src[3] << 32U)
         | ((uint64_t)src[4] << 24U)
         | ((uint64_t)src[5] << 16U)
         | ((uint64_t)src[6] << 8U)
         | ((uint64_t)src[7]);
}

/* 1. Exact Moreau Deadzone Split & Reconstruction */
void rosetta_moreau_split3d(
    const int32_t eps_raw[3],
    int32_t care_c,
    int32_t eps_damped_out[3],
    int32_t eps_residue_out[3]
) {
    int i;
    if (eps_raw == NULL || eps_damped_out == NULL || eps_residue_out == NULL) {
        return;
    }
    for (i = 0; i < 3; ++i) {
        int32_t d = rosetta_moreau_deadzone(eps_raw[i], care_c);
        int64_t r = (int64_t)eps_raw[i] - (int64_t)d;
        eps_damped_out[i] = d;
        eps_residue_out[i] = (int32_t)r;
    }
}

void rosetta_moreau_reconstruct3d(
    const int32_t phi_c[3],
    const int32_t xi[3],
    const int32_t u_act[3],
    const int32_t eps_damped[3],
    const int32_t eps_residue[3],
    int32_t eps_raw_rec_out[3],
    int32_t x_pre_rec_out[3]
) {
    int i;
    if (phi_c == NULL || xi == NULL || u_act == NULL
        || eps_damped == NULL || eps_residue == NULL
        || eps_raw_rec_out == NULL || x_pre_rec_out == NULL) {
        return;
    }
    for (i = 0; i < 3; ++i) {
        int64_t e_rec = (int64_t)eps_damped[i] + (int64_t)eps_residue[i];
        int64_t y_raw_rec = (int64_t)phi_c[i] + (int64_t)eps_residue[i];
        int64_t x_rec = y_raw_rec - (int64_t)xi[i] - (int64_t)u_act[i] - e_rec;
        eps_raw_rec_out[i] = (int32_t)e_rec;
        x_pre_rec_out[i] = (int32_t)x_rec;
    }
}

/* 2. Non-Linear 64-Bit Palindromic Feistel Involution */
static uint32_t rotl32(uint32_t x, uint32_t n) {
    return (x << n) | (x >> (32U - n));
}

static uint32_t feistel_round_fn(uint32_t r, uint32_t key) {
    uint32_t v0 = r ^ key;
    uint32_t v1 = rotl32(v0, 7U) + 0x9E3779B9U;
    uint32_t v2 = v1 ^ rotl32(v1, 13U);
    uint32_t v3 = (uint32_t)((uint64_t)v2 * 0x85EBCA6BULL);
    return v3 ^ (v2 >> 16U);
}

uint64_t rosetta_feistel64_involution(uint64_t word, uint32_t key32) {
    /*
     * Palindromic composition: tau_k1 o swap o tau_k2 o swap o tau_k1
     * Guarantees F(F(word)) == word for all 64-bit words while scrambling both halves.
     */
    uint32_t k1 = key32 ^ 0xA5A55A5AU;
    uint32_t k2 = rotl32(key32, 11U) ^ 0x3C3CC3C3U;
    uint32_t l = (uint32_t)(word >> 32U);
    uint32_t r = (uint32_t)(word & 0xFFFFFFFFULL);
    uint32_t tmp;

    /* Round 1: tau_k1 */
    l ^= feistel_round_fn(r, k1);
    /* Swap */
    tmp = l; l = r; r = tmp;
    /* Round 2: tau_k2 */
    l ^= feistel_round_fn(r, k2);
    /* Swap */
    tmp = l; l = r; r = tmp;
    /* Round 3: tau_k1 */
    l ^= feistel_round_fn(r, k1);

    return ((uint64_t)l << 32U) | (uint64_t)r;
}

uint64_t rosetta_feistel64_return_bus_xor(
    uint64_t orig_word,
    uint64_t rx_bus_word,
    uint32_t rx_key32
) {
    uint64_t recovered = rosetta_feistel64_involution(rx_bus_word, rx_key32);
    return recovered ^ orig_word;
}

/* 3. Discrete Clock-Coordinate & Settling Guard */
void rosetta_clock_guard_init(
    rosetta_clock_guard_t *cg,
    uint64_t start_n,
    uint64_t n_star_limit,
    uint16_t tau_hold_min
) {
    cg->expected_n = start_n;
    cg->n_star_limit = n_star_limit;
    cg->tau_hold_min = tau_hold_min;
    cg->hold_cnt = 0U;
    cg->coord_fault_latched = 0U;
    cg->initialized = 1U;
}

void rosetta_clock_guard_step(
    rosetta_clock_guard_t *cg,
    uint64_t incoming_n,
    uint8_t candidate_valid,
    uint8_t candidate_changed,
    uint8_t commit_attempt,
    rosetta_clock_guard_out_t *out
) {
    uint8_t window_open;
    uint8_t hold_ok;

    if (cg->initialized == 0U || cg->coord_fault_latched != 0U) {
        cg->coord_fault_latched = 1U;
        out->current_n = incoming_n;
        out->hold_cnt = cg->hold_cnt;
        out->coord_fault = 1U;
        out->hold_violation = 0U;
        out->window_expired = 0U;
        out->cycle_window_ok = 0U;
        return;
    }

    if (incoming_n != cg->expected_n || cg->expected_n == UINT64_MAX) {
        cg->coord_fault_latched = 1U;
        out->current_n = incoming_n;
        out->hold_cnt = cg->hold_cnt;
        out->coord_fault = 1U;
        out->hold_violation = 0U;
        out->window_expired = 0U;
        out->cycle_window_ok = 0U;
        return;
    }

    cg->expected_n += 1ULL;

    if (candidate_valid == 0U || candidate_changed != 0U) {
        cg->hold_cnt = 0U;
    } else if (cg->hold_cnt < 0xFFFFU) {
        cg->hold_cnt = (uint16_t)(cg->hold_cnt + 1U);
    }

    window_open = (incoming_n < cg->n_star_limit) ? 1U : 0U;
    hold_ok = (cg->hold_cnt >= cg->tau_hold_min) ? 1U : 0U;

    out->current_n = incoming_n;
    out->hold_cnt = cg->hold_cnt;
    out->coord_fault = 0U;
    out->window_expired = (window_open == 0U) ? 1U : 0U;
    out->hold_violation = (commit_attempt != 0U && window_open != 0U && hold_ok == 0U) ? 1U : 0U;
    out->cycle_window_ok = (candidate_valid != 0U && candidate_changed == 0U
                            && window_open != 0U && hold_ok != 0U) ? 1U : 0U;
}

/* 4. Non-Erasing 64x256-Bit Finite Boundary Ring Bank */
static uint32_t pack_5bit_signed(int32_t r) {
    int32_t clamped = r;
    if (clamped < -15) clamped = -15;
    if (clamped > 15)  clamped = 15;
    return (uint32_t)clamped & 0x1FU;
}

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
) {
    uint32_t header32;
    uint8_t hash_in[32];
    uint8_t digest[32];
    uint64_t tag64;

    header32 = pack_5bit_signed(eps_residue[0])
             | (pack_5bit_signed(eps_residue[1]) << 5U)
             | (pack_5bit_signed(eps_residue[2]) << 10U)
             | (((uint32_t)(monotone_fuse != 0U ? 1U : 0U)) << 15U)
             | ((uint32_t)verdict << 16U)
             | ((uint32_t)epoch_low << 24U);

    write_be32(&out_frame->bytes[0], header32);
    write_be64(&out_frame->bytes[4], cycle_n);
    write_be32(&out_frame->bytes[12], tau_return);
    write_be64(&out_frame->bytes[16], l01_seal);

    write_be64(&hash_in[0], prev_chain_tag64);
    memcpy(&hash_in[8], &out_frame->bytes[0], 24U);
    rosetta_sha256_bytes(hash_in, sizeof(hash_in), digest);
    tag64 = read_be64(digest);

    write_be64(&out_frame->bytes[24], tag64);
    if (new_chain_tag64_out != NULL) {
        *new_chain_tag64_out = tag64;
    }
}

void rosetta_boundary_ring_init(rosetta_boundary_ring_t *bank) {
    memset(bank, 0, sizeof(*bank));
    bank->verdict = (uint8_t)VERDICT_HOLD;
    bank->rail_mv = RAIL_MV_REST;
    bank->chain_tag64 = 0x524F534554544131ULL; /* "ROSETTA1" genesis anchor */
}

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
) {
    if (bank == NULL) {
        return (uint8_t)VERDICT_KILL;
    }

    /* Level 01 archival drain requires canonical L01 token; spoofed drain blows fuse */
    if (l01_drain_ack != 0U) {
        if (l01_seal != L01_CANONICAL_TOKEN) {
            bank->monotone_or_fuse = 1U;
            bank->verdict = (uint8_t)VERDICT_KILL;
            bank->rail_mv = RAIL_MV_REST;
            return bank->verdict;
        }
        if (bank->used_slots > 0U) {
            bank->rd_ptr = (uint8_t)((bank->rd_ptr + 1U) & (BOUNDARY_RING_SLOTS - 1U));
            bank->used_slots = (uint8_t)(bank->used_slots - 1U);
            bank->bits_used = (uint32_t)bank->used_slots * BOUNDARY_FRAME_BITS;
            bank->total_archived_ever += 1ULL;
        }
    }

    /* Level 01 monotone fuse reset allowed ONLY when capacity exists & L01 seal present */
    if (l01_reset_fuse != 0U && commit_req == 0U) {
        if (l01_seal == L01_CANONICAL_TOKEN && bank->used_slots < BOUNDARY_RING_SLOTS) {
            bank->monotone_or_fuse = 0U;
            bank->verdict = (uint8_t)VERDICT_HOLD;
            bank->rail_mv = RAIL_MV_REST;
            return bank->verdict;
        }
        bank->monotone_or_fuse = 1U;
        bank->verdict = (uint8_t)VERDICT_KILL;
        bank->rail_mv = RAIL_MV_REST;
        return bank->verdict;
    }

    if (bank->monotone_or_fuse != 0U) {
        bank->verdict = (uint8_t)VERDICT_KILL;
        bank->rail_mv = RAIL_MV_REST;
        return bank->verdict;
    }

    if (commit_req != 0U) {
        if (bank->used_slots >= BOUNDARY_RING_SLOTS) {
            /* 100% capacity ceiling hit -> monotone KILL without overwriting slot 0 */
            bank->monotone_or_fuse = 1U;
            bank->verdict = (uint8_t)VERDICT_KILL;
            bank->rail_mv = RAIL_MV_REST;
            return bank->verdict;
        }
        if (anomaly_trap_req != 0U) {
            bank->verdict = (uint8_t)VERDICT_TRAP;
            bank->rail_mv = RAIL_MV_REST;
            return bank->verdict;
        }
        if (zero_residual_ok == 0U || trinity_xor_ok == 0U || l01_seal == 0ULL) {
            bank->verdict = (uint8_t)VERDICT_HOLD;
            bank->rail_mv = RAIL_MV_REST;
            return bank->verdict;
        }
        if (eps_residue == NULL
            || eps_residue[0] < -WORM_RESIDUE_MAX_5B || eps_residue[0] > WORM_RESIDUE_MAX_5B
            || eps_residue[1] < -WORM_RESIDUE_MAX_5B || eps_residue[1] > WORM_RESIDUE_MAX_5B
            || eps_residue[2] < -WORM_RESIDUE_MAX_5B || eps_residue[2] > WORM_RESIDUE_MAX_5B) {
            /* Refuse silent 5-bit residue clamping -> fail-closed monotone KILL */
            bank->monotone_or_fuse = 1U;
            bank->verdict = (uint8_t)VERDICT_KILL;
            bank->rail_mv = RAIL_MV_REST;
            return bank->verdict;
        }
        {
            rosetta_worm_frame256_t fr;
            uint64_t next_tag = 0ULL;
            rosetta_pack_worm_frame256(
                eps_residue,
                (uint8_t)VERDICT_OPEN,
                0U,
                epoch_low,
                cycle_n,
                tau_return,
                l01_seal,
                bank->chain_tag64,
                &fr,
                &next_tag
            );
            bank->slots[bank->wr_ptr] = fr;
            bank->wr_ptr = (uint8_t)((bank->wr_ptr + 1U) & (BOUNDARY_RING_SLOTS - 1U));
            bank->used_slots = (uint8_t)(bank->used_slots + 1U);
            bank->bits_used = (uint32_t)bank->used_slots * BOUNDARY_FRAME_BITS;
            bank->total_committed_ever += 1ULL;
            bank->chain_tag64 = next_tag;
            bank->verdict = (uint8_t)VERDICT_OPEN;
            bank->rail_mv = RAIL_MV_OPEN;
            return bank->verdict;
        }
    }

    bank->verdict = (anomaly_trap_req != 0U) ? (uint8_t)VERDICT_TRAP : (uint8_t)VERDICT_HOLD;
    bank->rail_mv = RAIL_MV_REST;
    return bank->verdict;
}

/* 5. Division-Free WHT8 & NTT8 over Fermat Prime p = 65537 */
void rosetta_wht8_forward(const int32_t in_vec[8], int64_t out_vec[8]) {
    int64_t s1[8];
    int64_t s2[8];
    int i;
    for (i = 0; i < 8; i += 2) {
        s1[i]     = (int64_t)in_vec[i] + (int64_t)in_vec[i + 1];
        s1[i + 1] = (int64_t)in_vec[i] - (int64_t)in_vec[i + 1];
    }
    for (i = 0; i < 8; i += 4) {
        s2[i]     = s1[i]     + s1[i + 2];
        s2[i + 1] = s1[i + 1] + s1[i + 3];
        s2[i + 2] = s1[i]     - s1[i + 2];
        s2[i + 3] = s1[i + 1] - s1[i + 3];
    }
    for (i = 0; i < 4; ++i) {
        out_vec[i]     = s2[i] + s2[i + 4];
        out_vec[i + 4] = s2[i] - s2[i + 4];
    }
}

int rosetta_wht8_roundtrip_and_parseval(
    const int32_t in_vec[8],
    const int64_t rx_freq_vec[8]
) {
    int64_t s1[8];
    int64_t s2[8];
    int64_t back[8];
    uint64_t e_time = 0ULL;
    uint64_t e_freq = 0ULL;
    int i;

    if (in_vec == NULL || rx_freq_vec == NULL) {
        return 0;
    }
    for (i = 0; i < 8; ++i) {
        int64_t x64 = (int64_t)in_vec[i];
        int64_t f64 = rx_freq_vec[i];
        if (x64 < -WHT8_MAX_TIME_MAG || x64 > WHT8_MAX_TIME_MAG
            || f64 < -WHT8_MAX_FREQ_MAG || f64 > WHT8_MAX_FREQ_MAG) {
            return 0;
        }
    }

    for (i = 0; i < 8; i += 2) {
        s1[i]     = rx_freq_vec[i] + rx_freq_vec[i + 1];
        s1[i + 1] = rx_freq_vec[i] - rx_freq_vec[i + 1];
    }
    for (i = 0; i < 8; i += 4) {
        s2[i]     = s1[i]     + s1[i + 2];
        s2[i + 1] = s1[i + 1] + s1[i + 3];
        s2[i + 2] = s1[i]     - s1[i + 2];
        s2[i + 3] = s1[i + 1] - s1[i + 3];
    }
    for (i = 0; i < 4; ++i) {
        back[i]     = s2[i] + s2[i + 4];
        back[i + 4] = s2[i] - s2[i + 4];
    }

    for (i = 0; i < 8; ++i) {
        int64_t x64 = (int64_t)in_vec[i];
        int64_t f64 = rx_freq_vec[i];
        if (back[i] != x64 * 8) {
            return 0;
        }
        e_time += (uint64_t)(x64 * x64);
        e_freq += (uint64_t)(f64 * f64);
    }
    return (e_freq == 8ULL * e_time) ? 1 : 0;
}

uint32_t rosetta_mod65537_reduce(uint32_t x) {
    /* Exact division-free Fermat reduction for ALL uint32_t: 2^16 == -1 (mod 65537) */
    uint32_t lo = x & 0xFFFFU;
    uint32_t hi = x >> 16U;
    int32_t diff = (int32_t)lo - (int32_t)hi;
    if (diff < 0) {
        diff += (int32_t)NTT65537_MOD;
    }
    return (uint32_t)diff;
}

uint32_t rosetta_mod65537_mul(uint32_t a, uint32_t b) {
    uint32_t prod;
    uint32_t lo;
    uint32_t hi;
    int32_t diff;
    a = rosetta_mod65537_reduce(a);
    b = rosetta_mod65537_reduce(b);
    if (a == 65536U && b == 65536U) {
        return 1U;
    }
    if (a == 65536U) {
        return (b == 0U) ? 0U : (NTT65537_MOD - b);
    }
    if (b == 65536U) {
        return (a == 0U) ? 0U : (NTT65537_MOD - a);
    }
    prod = a * b;
    lo = prod & 0xFFFFU;
    hi = prod >> 16U;
    diff = (int32_t)lo - (int32_t)hi;
    if (diff < 0) {
        diff += (int32_t)NTT65537_MOD;
    }
    return (uint32_t)diff;
}

static void ntt65537_butterfly(uint32_t *u, uint32_t *v, uint16_t w) {
    uint32_t t = rosetta_mod65537_mul(*v, (uint32_t)w);
    uint32_t sum = *u + t;
    uint32_t diff;
    if (sum >= NTT65537_MOD) {
        sum -= NTT65537_MOD;
    }
    diff = (*u >= t) ? (*u - t) : (*u + NTT65537_MOD - t);
    *u = sum;
    *v = diff;
}

static void ntt8_65537_core(
    const uint32_t in_vec[8],
    uint32_t out_vec[8],
    const uint16_t roots[4]
) {
    uint32_t a[8];
    uint32_t i;
    for (i = 0U; i < 8U; ++i) {
        a[i] = rosetta_mod65537_reduce(in_vec[BITREV8_LUT[i]]);
    }
    for (i = 0U; i < 8U; i += 2U) {
        ntt65537_butterfly(&a[i], &a[i + 1U], roots[0]);
    }
    for (i = 0U; i < 8U; i += 4U) {
        ntt65537_butterfly(&a[i],      &a[i + 2U], roots[0]);
        ntt65537_butterfly(&a[i + 1U], &a[i + 3U], roots[2]);
    }
    for (i = 0U; i < 4U; ++i) {
        ntt65537_butterfly(&a[i], &a[i + 4U], roots[i]);
    }
    for (i = 0U; i < 8U; ++i) {
        out_vec[i] = a[i];
    }
}

void rosetta_ntt8_65537_forward(const uint32_t in_vec[8], uint32_t freq_out[8]) {
    ntt8_65537_core(in_vec, freq_out, NTT8_OMEGA_FWD);
}

void rosetta_ntt8_65537_inverse(const uint32_t freq_in[8], uint32_t time_out[8]) {
    uint32_t raw[8];
    uint32_t i;
    ntt8_65537_core(freq_in, raw, NTT8_OMEGA_INV);
    for (i = 0U; i < 8U; ++i) {
        time_out[i] = rosetta_mod65537_mul(raw[i], NTT65537_INV_N8);
    }
}

int rosetta_ntt8_65537_verify_parseval(
    const uint32_t in_vec[8],
    const uint32_t freq_vec[8]
) {
    uint32_t e_time = 0U;
    uint32_t e_freq = 0U;
    uint32_t i;
    if (in_vec == NULL || freq_vec == NULL) {
        return 0;
    }
    for (i = 0U; i < 8U; ++i) {
        if (in_vec[i] >= NTT65537_MOD || freq_vec[i] >= NTT65537_MOD) {
            return 0;
        }
    }
    for (i = 0U; i < 8U; ++i) {
        uint32_t dual_idx = (8U - i) & 7U;
        e_time += rosetta_mod65537_mul(in_vec[i], in_vec[i]);
        if (e_time >= NTT65537_MOD) {
            e_time -= NTT65537_MOD;
        }
        e_freq += rosetta_mod65537_mul(freq_vec[i], freq_vec[dual_idx]);
        if (e_freq >= NTT65537_MOD) {
            e_freq -= NTT65537_MOD;
        }
    }
    return (rosetta_mod65537_mul(e_time, 8U) == e_freq) ? 1 : 0;
}

/* 6. Canonical 64-Byte BIG_ENDIAN Wire Codec & FIPS 180-4 SHA-256 Five-Pillar Gate */
void rosetta_pack_canonical_wire64(
    const rosetta_wire_req_t *req,
    const uint8_t prev_sha256[32],
    uint8_t verdict,
    uint8_t out_bytes[64]
) {
    /*
     * Naturally aligned 64-byte BIG_ENDIAN wire layout (zero field truncation):
     *   [0..6]   prev_sha256[0..6] (56-bit inline anchor; full 256-bit prev_sha256 is hashed in chain_input)
     *   [7]      pillar_id         (full 8-bit field)
     *   [8..15]  cycle_n           (64-bit BE, 8B aligned)
     *   [16..23] n_star_limit      (64-bit BE, 8B aligned)
     *   [24..31] state_word        (64-bit BE, 8B aligned)
     *   [32..39] rx_loopback_word  (64-bit BE, 8B aligned)
     *   [40..43] integrity_num     (32-bit BE, 4B aligned)
     *   [44..47] integrity_den     (32-bit BE, 4B aligned)
     *   [48..51] feistel_key32     (32-bit BE, 4B aligned)
     *   [52..53] requested_mv      (16-bit BE, 2B aligned)
     *   [54]     verdict           (8-bit)
     *   [55]     flags             (8-bit)
     *   [56..63] l01_seal_tag      (full 64-bit BE, 8B aligned — zero MSB truncation!)
     */
    uint8_t flags = 0U;
    if (out_bytes == NULL) {
        return;
    }
    memset(out_bytes, 0, 64U);
    if (req == NULL || prev_sha256 == NULL) {
        return;
    }
    memcpy(&out_bytes[0], prev_sha256, 7U);
    out_bytes[7] = req->pillar_id;
    write_be64(&out_bytes[8],  req->cycle_n);
    write_be64(&out_bytes[16], req->n_star_limit);
    write_be64(&out_bytes[24], req->state_word);
    write_be64(&out_bytes[32], req->rx_loopback_word);
    write_be32(&out_bytes[40], req->integrity_num);
    write_be32(&out_bytes[44], req->integrity_den);
    write_be32(&out_bytes[48], req->feistel_key32);
    write_be16(&out_bytes[52], req->requested_mv);
    out_bytes[54] = verdict;
    if (req->is_pressure != 0U)    flags |= 0x01U;
    if (req->ambiguity_flag != 0U) flags |= 0x02U;
    if (req->swarm_conflict != 0U) flags |= 0x04U;
    if (req->l01_warrant_ok != 0U) flags |= 0x08U;
    if (req->hw_readback_ok != 0U) flags |= 0x10U;
    out_bytes[55] = flags;
    write_be64(&out_bytes[56], req->l01_seal_tag);
}

static void append_wire_sha256(
    rosetta_wire_gate_t *sys,
    const rosetta_wire_req_t *req,
    uint8_t verdict
) {
    uint8_t wire64[64];
    uint8_t chain_input[96];
    rosetta_pack_canonical_wire64(req, sys->chain_sha256, verdict, wire64);
    memcpy(&chain_input[0], sys->chain_sha256, 32U);
    memcpy(&chain_input[32], wire64, 64U);
    rosetta_sha256_bytes(chain_input, sizeof(chain_input), sys->chain_sha256);
}

void rosetta_wire_gate_init(rosetta_wire_gate_t *sys) {
    static const char genesis_tag[] = "ROSETTA_OMNI_WIRE64_V1_1";
    memset(sys, 0, sizeof(*sys));
    sys->verdict = (uint8_t)VERDICT_HOLD;
    sys->expected_n = 1ULL;
    sys->output_mv = RAIL_MV_REST;
    rosetta_sha256_bytes((const uint8_t *)genesis_tag, sizeof(genesis_tag) - 1U, sys->chain_sha256);
}

uint8_t rosetta_wire_gate_dispatch(
    rosetta_wire_gate_t *sys,
    const rosetta_wire_req_t *req
) {
    int clock_ok;
    int topo_ok;
    int integ_ok;

    if (sys->monotone_kill_fuse != 0U) {
        sys->verdict = (uint8_t)VERDICT_KILL;
        sys->output_mv = RAIL_MV_REST;
        return sys->verdict;
    }

    clock_ok = (req->cycle_n == sys->expected_n && sys->expected_n != UINT64_MAX) ? 1 : 0;
    if (clock_ok != 0) {
        sys->expected_n += 1ULL;
    }

    topo_ok = (rosetta_feistel64_return_bus_xor(
                   req->state_word, req->rx_loopback_word, req->feistel_key32
               ) == 0ULL) ? 1 : 0;

    if (sys == NULL) {
        return (uint8_t)VERDICT_KILL;
    }
    if (req == NULL) {
        sys->monotone_kill_fuse = 1U;
        sys->verdict = (uint8_t)VERDICT_KILL;
        sys->output_mv = RAIL_MV_REST;
        return sys->verdict;
    }

    integ_ok = (req->integrity_den > 0U
                && req->integrity_num <= req->integrity_den
                && ((uint64_t)req->integrity_num * (uint64_t)INTEGRITY_EXACT_DEN
                    >= (uint64_t)INTEGRITY_MIN_NUM * (uint64_t)req->integrity_den)) ? 1 : 0;

    if (clock_ok == 0
        || topo_ok == 0
        || integ_ok == 0
        || req->requested_mv == 0U
        || req->requested_mv > RAIL_MV_OPEN
        || req->is_pressure != 0U
        || req->ambiguity_flag != 0U
        || req->pillar_id < PILLAR_I_GATE_EVAL
        || req->pillar_id > PILLAR_V_SWARM_COORD) {
        sys->monotone_kill_fuse = 1U;
        sys->verdict = (uint8_t)VERDICT_KILL;
        sys->output_mv = RAIL_MV_REST;
        append_wire_sha256(sys, req, (uint8_t)VERDICT_KILL);
        return sys->verdict;
    }

    if (sys->trap_latch != 0U
        || req->swarm_conflict != 0U
        || req->cycle_n >= req->n_star_limit) {
        sys->trap_latch = 1U;
        sys->verdict = (uint8_t)VERDICT_TRAP;
        sys->output_mv = RAIL_MV_REST;
        append_wire_sha256(sys, req, (uint8_t)VERDICT_TRAP);
        return sys->verdict;
    }

    if (req->pillar_id == PILLAR_II_LEDGER_COMMIT) {
        if (req->l01_warrant_ok != 0U
            && req->hw_readback_ok != 0U
            && req->l01_seal_tag != 0ULL) {
            sys->verdict = (uint8_t)VERDICT_OPEN;
            sys->output_mv = req->requested_mv;
            append_wire_sha256(sys, req, (uint8_t)VERDICT_OPEN);
            return sys->verdict;
        }
    }

    sys->verdict = (uint8_t)VERDICT_HOLD;
    sys->output_mv = RAIL_MV_REST;
    return sys->verdict;
}

int rosetta_wire_gate_l01_recover(
    rosetta_wire_gate_t *sys,
    uint64_t l01_token,
    uint8_t clear_trap,
    uint8_t reset_kill
) {
    static const char recovery_marker[] = "L01_RECOVERY_WITNESS";
    uint8_t chain_in[52];

    if (l01_token != L01_CANONICAL_TOKEN) {
        return 0;
    }
    if (clear_trap != 0U && sys->monotone_kill_fuse == 0U) {
        sys->trap_latch = 0U;
        sys->verdict = (uint8_t)VERDICT_HOLD;
        sys->output_mv = RAIL_MV_REST;
    }
    if (reset_kill != 0U) {
        sys->monotone_kill_fuse = 0U;
        sys->trap_latch = 0U;
        sys->verdict = (uint8_t)VERDICT_HOLD;
        sys->output_mv = RAIL_MV_REST;
    }
    /* Append recovery witness to SHA-256 chain; never erase chain or roll back expected_n */
    memcpy(&chain_in[0], sys->chain_sha256, 32U);
    memcpy(&chain_in[32], recovery_marker, 20U);
    rosetta_sha256_bytes(chain_in, sizeof(chain_in), sys->chain_sha256);
    return 1;
}
