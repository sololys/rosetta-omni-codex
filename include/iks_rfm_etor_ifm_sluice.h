#ifndef IKS_RFM_ETOR_IFM_SLUICE_H
#define IKS_RFM_ETOR_IFM_SLUICE_H

/*
 * Rosetta-OMNI-Codex v1.3 — Elementary Consequence Sluice Chain
 * (IKS -> RFM (A, B, P) -> Rosetta -> E-TOR / DST -> Monotonic IFM OR-Fuse)
 * =========================================================================
 * Zero floating-point, zero hardware multipliers (0 DSP), cycle-accurate C11
 * twin of rtl/iks_rfm_etor_ifm_sluice.sv and engines/iks_rfm_etor_ifm_sluice.py.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    IREI_GATE_KILL = 0x00u,
    IREI_GATE_HOLD = 0x3Cu,
    IREI_GATE_TRAP = 0x5Au,
    IREI_GATE_OPEN = 0xA5u
};

#define IREI_LAT_ACTIVE_MAX   25000u
#define IREI_LAT_LOCKED_MAX   30000u
#define IREI_HEAT_KRJ_PER_BIT 2854u
#define IREI_L01_TOKEN_MAGIC  0x5249534Fu
#define IREI_WAL_GENESIS_TAG  0x811C9DC5u

typedef struct {
    uint16_t last_tick;
    uint32_t rfm_a;
    uint32_t rfm_b;
    uint8_t  rfm_p;
    uint16_t rosetta_tag_q;
    uint16_t cand_ifm_q;
    uint16_t ifm_fuse_q;
    uint8_t  kill_latched;
    uint8_t  trap_latched;
    uint16_t commit_count;
    uint32_t wal_tag;
} irei_sluice_state_t;

typedef struct {
    uint16_t tick_in;
    uint16_t s_a;
    uint16_t s_b;
    uint16_t m_ab;
    uint16_t m_ba;
    uint32_t rfm_fault_xor;
    uint16_t tag_sym;
    uint16_t tag_ctl;
    uint16_t tag_hw;
    uint16_t cand_ifm_mask;
    uint16_t ifm_clear_mask;
    int16_t  g_barrier;
    uint16_t pi_risk;
    uint16_t tau_limit;
    uint16_t latency_ticks;
    uint16_t paid_heat_krj;
    uint16_t w_ext_id;
    uint8_t  claim_d2_reversible;
    uint8_t  req_raw_export;
    uint8_t  l01_reset_stb;
    uint32_t l01_token;
} irei_step_in_t;

typedef struct {
    uint8_t  gate_state;
    uint16_t rail_mv;
    uint8_t  rfm_p;
    uint16_t ifm_fuse;
    uint8_t  kill_latched;
    uint8_t  trap_latched;
    uint16_t commit_count;
    uint32_t wal_tag;
} irei_step_out_t;

void irei_naive_simultaneous_step(
    uint16_t s_a,
    uint16_t s_b,
    uint16_t m_ab,
    uint16_t m_ba,
    uint16_t *out_a,
    uint16_t *out_b
);

uint32_t irei_iks_feistel_fwd(
    uint16_t s_a,
    uint16_t s_b,
    uint16_t m_ab,
    uint16_t m_ba
);

uint32_t irei_iks_feistel_inv(
    uint32_t packed_t,
    uint16_t m_ab,
    uint16_t m_ba
);

uint16_t irei_landauer_krj(uint16_t n_bits);

void irei_sluice_init(irei_sluice_state_t *st);

void irei_sluice_step(
    irei_sluice_state_t *st,
    const irei_step_in_t *in,
    irei_step_out_t *out
);

#ifdef __cplusplus
}
#endif

#endif /* IKS_RFM_ETOR_IFM_SLUICE_H */
