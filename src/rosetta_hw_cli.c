/*
 * Rosetta-OMNI-Codex v1.1 — C11 Hardware Primitives & Wire64 Parity Runner
 * ========================================================================
 */

#include "rosetta_hw_primitives.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    /* 1. Moreau split & lossless reconstruction */
    const int32_t eps_raw[3] = {3, -12, 5};
    const int32_t x_pre[3]   = {40, -15, 7};
    const int32_t xi[3]      = {10, 5, -2};
    const int32_t u_act[3]   = {-4, 3, 1};
    int32_t eps_d[3];
    int32_t eps_r[3];
    int32_t phi_c[3];
    int32_t eps_rec[3];
    int32_t x_rec[3];
    int i;

    rosetta_moreau_split3d(eps_raw, 5, eps_d, eps_r);
    for (i = 0; i < 3; ++i) {
        phi_c[i] = x_pre[i] + xi[i] + u_act[i] + eps_d[i];
    }
    rosetta_moreau_reconstruct3d(phi_c, xi, u_act, eps_d, eps_r, eps_rec, x_rec);
    printf(
        "HWVEC tag=MOREAU d=%d,%d,%d r=%d,%d,%d er=%d,%d,%d xr=%d,%d,%d\n",
        (int)eps_d[0], (int)eps_d[1], (int)eps_d[2],
        (int)eps_r[0], (int)eps_r[1], (int)eps_r[2],
        (int)eps_rec[0], (int)eps_rec[1], (int)eps_rec[2],
        (int)x_rec[0], (int)x_rec[1], (int)x_rec[2]
    );

    /* 2. Feistel64 return-bus sluice */
    {
        uint64_t orig = 0xCAFEBABEDEADBEEFULL;
        uint32_t key  = 0x13579BDFU;
        uint64_t tx   = rosetta_feistel64_involution(orig, key);
        uint64_t xdiff0 = rosetta_feistel64_return_bus_xor(orig, tx, key);
        uint64_t xdiff1 = rosetta_feistel64_return_bus_xor(orig, tx ^ 1ULL, key);
        uint64_t xdiff2 = rosetta_feistel64_return_bus_xor(orig, tx, 0x13579BDEU);

        printf(
            "HWVEC tag=FEISTEL_CLEAN tx=0x%016" PRIx64 " xor=0x%016" PRIx64 " ok=%d\n",
            tx, xdiff0, xdiff0 == 0ULL ? 1 : 0
        );
        printf("HWVEC tag=FEISTEL_WIRE_FLIP ok=%d\n", xdiff1 == 0ULL ? 1 : 0);
        printf("HWVEC tag=FEISTEL_KEY_DRIFT ok=%d\n", xdiff2 == 0ULL ? 1 : 0);
    }

    /* 3. Clock coordinate guard */
    {
        rosetta_clock_guard_t cg;
        rosetta_clock_guard_out_t o;
        rosetta_clock_guard_init(&cg, 10ULL, 14ULL, 2U);

        rosetta_clock_guard_step(&cg, 10ULL, 1U, 0U, 1U, &o);
        printf("HWVEC tag=CG_STEP1 hcnt=%u cf=%u hv=%u we=%u ok=%u\n",
               (unsigned)o.hold_cnt, (unsigned)o.coord_fault, (unsigned)o.hold_violation,
               (unsigned)o.window_expired, (unsigned)o.cycle_window_ok);

        rosetta_clock_guard_step(&cg, 11ULL, 1U, 0U, 1U, &o);
        printf("HWVEC tag=CG_STEP2 hcnt=%u cf=%u hv=%u we=%u ok=%u\n",
               (unsigned)o.hold_cnt, (unsigned)o.coord_fault, (unsigned)o.hold_violation,
               (unsigned)o.window_expired, (unsigned)o.cycle_window_ok);

        rosetta_clock_guard_step(&cg, 12ULL, 1U, 1U, 0U, &o);
        printf("HWVEC tag=CG_STEP3 hcnt=%u cf=%u hv=%u we=%u ok=%u\n",
               (unsigned)o.hold_cnt, (unsigned)o.coord_fault, (unsigned)o.hold_violation,
               (unsigned)o.window_expired, (unsigned)o.cycle_window_ok);

        rosetta_clock_guard_step(&cg, 13ULL, 1U, 0U, 0U, &o);
        rosetta_clock_guard_step(&cg, 14ULL, 1U, 0U, 0U, &o);
        printf("HWVEC tag=CG_STEP5 hcnt=%u cf=%u hv=%u we=%u ok=%u\n",
               (unsigned)o.hold_cnt, (unsigned)o.coord_fault, (unsigned)o.hold_violation,
               (unsigned)o.window_expired, (unsigned)o.cycle_window_ok);

        rosetta_clock_guard_step(&cg, 99ULL, 1U, 0U, 0U, &o);
        printf("HWVEC tag=CG_JUMP cf=%u ok=%u\n",
               (unsigned)o.coord_fault, (unsigned)o.cycle_window_ok);
    }

    /* 4. Finite 64x256-bit boundary ring */
    {
        rosetta_boundary_ring_t bank;
        const uint64_t l01_tok = 0x5249534F525F4C31ULL;
        const int32_t res_zero[3] = {0, 0, 0};
        uint64_t k;

        rosetta_boundary_ring_init(&bank);
        for (k = 0ULL; k < 64ULL; ++k) {
            (void)rosetta_boundary_ring_step(
                &bank, 1U, 1U, 1U, 0U, 0U, 0U, l01_tok, k + 1ULL, 2U, 0U, res_zero
            );
        }
        printf("HWVEC tag=RING_FULL64 v=0x%02x mv=%u used=%u fuse=%u comm=%" PRIu64 " arch=%" PRIu64 "\n",
               (unsigned)bank.verdict, (unsigned)bank.rail_mv, (unsigned)bank.used_slots,
               (unsigned)bank.monotone_or_fuse, bank.total_committed_ever, bank.total_archived_ever);

        (void)rosetta_boundary_ring_step(
            &bank, 1U, 1U, 1U, 0U, 0U, 0U, l01_tok, 65ULL, 2U, 0U, res_zero
        );
        printf("HWVEC tag=RING_SAT_KILL v=0x%02x mv=%u used=%u fuse=%u comm=%" PRIu64 " arch=%" PRIu64 "\n",
               (unsigned)bank.verdict, (unsigned)bank.rail_mv, (unsigned)bank.used_slots,
               (unsigned)bank.monotone_or_fuse, bank.total_committed_ever, bank.total_archived_ever);

        (void)rosetta_boundary_ring_step(
            &bank, 0U, 1U, 1U, 0U, 1U, 1U, l01_tok, 66ULL, 2U, 0U, res_zero
        );
        printf("HWVEC tag=RING_L01_DRAIN_RECOVER v=0x%02x mv=%u used=%u fuse=%u comm=%" PRIu64 " arch=%" PRIu64 "\n",
               (unsigned)bank.verdict, (unsigned)bank.rail_mv, (unsigned)bank.used_slots,
               (unsigned)bank.monotone_or_fuse, bank.total_committed_ever, bank.total_archived_ever);
    }

    /* 5A. WHT8 */
    {
        const int32_t wx[8] = {12, -5, 0, 33, -19, 8, 101, -42};
        int64_t wf[8];
        int ok_clean;
        int ok_tamper;

        rosetta_wht8_forward(wx, wf);
        ok_clean = rosetta_wht8_roundtrip_and_parseval(wx, wf);
        printf("HWVEC tag=WHT8_CLEAN f=%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64
               ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64 " ok=%d\n",
               wf[0], wf[1], wf[2], wf[3], wf[4], wf[5], wf[6], wf[7], ok_clean);
        wf[0] += 1;
        ok_tamper = rosetta_wht8_roundtrip_and_parseval(wx, wf);
        printf("HWVEC tag=WHT8_TAMPER ok=%d\n", ok_tamper);
    }

    /* 5B. NTT8 mod 65537 */
    {
        const uint32_t nin[8] = {0U, 1U, 42U, 1024U, 32768U, 65535U, 65536U, 17U};
        uint32_t nfreq[8];
        uint32_t nback[8];

        rosetta_ntt8_65537_forward(nin, nfreq);
        rosetta_ntt8_65537_inverse(nfreq, nback);
        printf("HWVEC tag=NTT8_FWD f=%u,%u,%u,%u,%u,%u,%u,%u\n",
               nfreq[0], nfreq[1], nfreq[2], nfreq[3], nfreq[4], nfreq[5], nfreq[6], nfreq[7]);
        printf("HWVEC tag=NTT8_INV t=%u,%u,%u,%u,%u,%u,%u,%u\n",
               nback[0], nback[1], nback[2], nback[3], nback[4], nback[5], nback[6], nback[7]);
    }

    /* 6. Canonical 64-byte BIG_ENDIAN Wire & SHA-256 Five-Pillar Gate (C11 <-> Python) */
    {
        rosetta_wire_gate_t wg;
        rosetta_wire_req_t req;
        char hex[65];
        uint64_t sword = 0x0123456789ABCDEFULL;
        uint32_t fkey  = 0xCAFE1234U;
        uint64_t loopw = rosetta_feistel64_involution(sword, fkey);

        rosetta_wire_gate_init(&wg);
        memset(&req, 0, sizeof(req));
        req.cycle_n = 1ULL;
        req.n_star_limit = 10ULL;
        req.state_word = sword;
        req.rx_loopback_word = loopw;
        req.feistel_key32 = fkey;
        req.integrity_num = 999U;
        req.integrity_den = 1000U;
        req.requested_mv = 5000U;
        req.pillar_id = PILLAR_I_GATE_EVAL;
        req.l01_warrant_ok = 1U;
        req.hw_readback_ok = 1U;
        req.l01_seal_tag = 0xABCD1234ULL;
        (void)rosetta_wire_gate_dispatch(&wg, &req);

        req.cycle_n = 2ULL;
        req.pillar_id = PILLAR_II_LEDGER_COMMIT;
        (void)rosetta_wire_gate_dispatch(&wg, &req);
        rosetta_hex_encode32(wg.chain_sha256, hex);
        printf("WIRE64 tag=OPEN_COMMIT v=0x%02x mv=%u sha=%s\n",
               (unsigned)wg.verdict, (unsigned)wg.output_mv, hex);

        req.cycle_n = 3ULL;
        req.pillar_id = PILLAR_V_SWARM_COORD;
        req.swarm_conflict = 1U;
        (void)rosetta_wire_gate_dispatch(&wg, &req);
        rosetta_hex_encode32(wg.chain_sha256, hex);
        printf("WIRE64 tag=SWARM_TRAP v=0x%02x mv=%u sha=%s\n",
               (unsigned)wg.verdict, (unsigned)wg.output_mv, hex);

        (void)rosetta_wire_gate_l01_recover(&wg, 0x5249534F525F4C31ULL, 1U, 0U);
        req.cycle_n = 4ULL;
        req.swarm_conflict = 0U;
        req.is_pressure = 1U;
        (void)rosetta_wire_gate_dispatch(&wg, &req);
        rosetta_hex_encode32(wg.chain_sha256, hex);
        printf("WIRE64 tag=PRESSURE_KILL v=0x%02x mv=%u fuse=%u sha=%s\n",
               (unsigned)wg.verdict, (unsigned)wg.output_mv,
               (unsigned)wg.monotone_kill_fuse, hex);
    }

    return 0;
}
