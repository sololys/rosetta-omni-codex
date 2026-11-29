#ifndef ROSETTA_SHA256_LEDGER_H
#define ROSETTA_SHA256_LEDGER_H

/*
 * Zero-Dependency FIPS 180-4 SHA-256 & Append-Only POSIX fsync Witness Chain
 * ==========================================================================
 * Boundary note: software append-only SHA-256 hash chain flushed via POSIX
 * fsync(); NOT physical WORM hardware media.
 */

#include <stddef.h>
#include <stdint.h>
#include "rosetta_omni_codex.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t state[8];
    uint64_t bitcount;
    uint8_t  buffer[64];
} rosetta_sha256_ctx_t;

typedef struct {
    uint64_t seq;
    uint8_t  prev_hash[32];
    uint8_t  entry_hash[32];
} rosetta_wal_tip_t;

void rosetta_sha256_init(rosetta_sha256_ctx_t *ctx);
void rosetta_sha256_update(rosetta_sha256_ctx_t *ctx, const uint8_t *data, size_t len);
void rosetta_sha256_final(rosetta_sha256_ctx_t *ctx, uint8_t digest[32]);
void rosetta_sha256_bytes(const uint8_t *data, size_t len, uint8_t digest[32]);
void rosetta_hex_encode32(const uint8_t digest[32], char hex_out[65]);

void rosetta_wal_tip_init(rosetta_wal_tip_t *tip);

int rosetta_wal_append_fsync(
    const char *path,
    rosetta_wal_tip_t *tip,
    uint64_t cycle_now,
    const rosetta_omni_result_t *res
);

int rosetta_wal_verify_file(const char *path, uint64_t *records_out);

#ifdef __cplusplus
}
#endif

#endif /* ROSETTA_SHA256_LEDGER_H */
