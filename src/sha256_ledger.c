/*
 * Zero-Dependency FIPS 180-4 SHA-256 & Append-Only POSIX fsync Witness Chain
 * ==========================================================================
 */

#define _POSIX_C_SOURCE 200809L

#include "sha256_ledger.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int is_lower_hex64(const char *s) {
    size_t i;
    for (i = 0U; i < 64U; ++i) {
        char c = s[i];
        int ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!ok) {
            return 0;
        }
    }
    return s[64U] == '\0' ? 1 : 0;
}

static const uint32_t K256[64] = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U,
    0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U,
    0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
    0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U,
    0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U,
    0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U,
    0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
    0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U
};

static uint32_t rotr32(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32U - n));
}

static void sha256_transform(rosetta_sha256_ctx_t *ctx, const uint8_t block[64]) {
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;
    size_t i;

    for (i = 0; i < 16U; ++i) {
        size_t j = i * 4U;
        w[i] = ((uint32_t)block[j] << 24U)
             | ((uint32_t)block[j + 1U] << 16U)
             | ((uint32_t)block[j + 2U] << 8U)
             | ((uint32_t)block[j + 3U]);
    }
    for (i = 16U; i < 64U; ++i) {
        uint32_t s0 = rotr32(w[i - 15U], 7U) ^ rotr32(w[i - 15U], 18U) ^ (w[i - 15U] >> 3U);
        uint32_t s1 = rotr32(w[i - 2U], 17U) ^ rotr32(w[i - 2U], 19U) ^ (w[i - 2U] >> 10U);
        w[i] = w[i - 16U] + s0 + w[i - 7U] + s1;
    }

    a = ctx->state[0];
    b = ctx->state[1];
    c = ctx->state[2];
    d = ctx->state[3];
    e = ctx->state[4];
    f = ctx->state[5];
    g = ctx->state[6];
    h = ctx->state[7];

    for (i = 0; i < 64U; ++i) {
        uint32_t S1 = rotr32(e, 6U) ^ rotr32(e, 11U) ^ rotr32(e, 25U);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + S1 + ch + K256[i] + w[i];
        uint32_t S0 = rotr32(a, 2U) ^ rotr32(a, 13U) ^ rotr32(a, 22U);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = S0 + maj;

        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }

    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
    ctx->state[5] += f;
    ctx->state[6] += g;
    ctx->state[7] += h;
}

void rosetta_sha256_init(rosetta_sha256_ctx_t *ctx) {
    ctx->state[0] = 0x6a09e667U;
    ctx->state[1] = 0xbb67ae85U;
    ctx->state[2] = 0x3c6ef372U;
    ctx->state[3] = 0xa54ff53aU;
    ctx->state[4] = 0x510e527fU;
    ctx->state[5] = 0x9b05688cU;
    ctx->state[6] = 0x1f83d9abU;
    ctx->state[7] = 0x5be0cd19U;
    ctx->bitcount = 0ULL;
    memset(ctx->buffer, 0, sizeof(ctx->buffer));
}

void rosetta_sha256_update(rosetta_sha256_ctx_t *ctx, const uint8_t *data, size_t len) {
    size_t idx = (size_t)((ctx->bitcount >> 3U) & 0x3FU);
    size_t i = 0U;
    ctx->bitcount += (uint64_t)len * 8ULL;

    if (idx > 0U) {
        size_t fill = 64U - idx;
        if (len < fill) {
            memcpy(ctx->buffer + idx, data, len);
            return;
        }
        memcpy(ctx->buffer + idx, data, fill);
        sha256_transform(ctx, ctx->buffer);
        i += fill;
    }
    while (i + 64U <= len) {
        sha256_transform(ctx, data + i);
        i += 64U;
    }
    if (i < len) {
        memcpy(ctx->buffer, data + i, len - i);
    }
}

void rosetta_sha256_final(rosetta_sha256_ctx_t *ctx, uint8_t digest[32]) {
    size_t idx = (size_t)((ctx->bitcount >> 3U) & 0x3FU);
    size_t i;
    ctx->buffer[idx++] = 0x80U;
    if (idx > 56U) {
        while (idx < 64U) {
            ctx->buffer[idx++] = 0U;
        }
        sha256_transform(ctx, ctx->buffer);
        idx = 0U;
    }
    while (idx < 56U) {
        ctx->buffer[idx++] = 0U;
    }
    for (i = 0U; i < 8U; ++i) {
        ctx->buffer[56U + i] = (uint8_t)(ctx->bitcount >> ((7U - i) * 8U));
    }
    sha256_transform(ctx, ctx->buffer);

    for (i = 0U; i < 8U; ++i) {
        digest[i * 4U]      = (uint8_t)(ctx->state[i] >> 24U);
        digest[i * 4U + 1U] = (uint8_t)(ctx->state[i] >> 16U);
        digest[i * 4U + 2U] = (uint8_t)(ctx->state[i] >> 8U);
        digest[i * 4U + 3U] = (uint8_t)(ctx->state[i]);
    }
}

void rosetta_sha256_bytes(const uint8_t *data, size_t len, uint8_t digest[32]) {
    rosetta_sha256_ctx_t ctx;
    rosetta_sha256_init(&ctx);
    rosetta_sha256_update(&ctx, data, len);
    rosetta_sha256_final(&ctx, digest);
}

void rosetta_hex_encode32(const uint8_t digest[32], char hex_out[65]) {
    static const char lut[16] = "0123456789abcdef";
    size_t i;
    for (i = 0U; i < 32U; ++i) {
        hex_out[i * 2U]      = lut[(digest[i] >> 4U) & 0x0FU];
        hex_out[i * 2U + 1U] = lut[digest[i] & 0x0FU];
    }
    hex_out[64] = '\0';
}

void rosetta_wal_tip_init(rosetta_wal_tip_t *tip) {
    memset(tip, 0, sizeof(*tip));
}

int rosetta_wal_append_fsync(
    const char *path,
    rosetta_wal_tip_t *tip,
    uint64_t cycle_now,
    const rosetta_omni_result_t *res
) {
    char prev_hex[65];
    char entry_hex[65];
    char payload[384];
    char line[512];
    uint8_t digest[32];
    uint64_t next_seq;
    int plen;
    int llen;
    int fd;
    ssize_t written;

    if (path == NULL || tip == NULL || res == NULL) {
        return -1;
    }

    next_seq = tip->seq + 1ULL;
    rosetta_hex_encode32(tip->entry_hash, prev_hex);

    plen = snprintf(
        payload,
        sizeof(payload),
        "seq=%" PRIu64 "|cycle=%" PRIu64 "|verdict=0x%02x|rail_mv=%u|stage=%u|"
        "fault=0x%08x|d2=%" PRIu64 "|entropy_rj=%" PRIu64 "|prev=%s",
        next_seq,
        cycle_now,
        (unsigned)res->verdict,
        (unsigned)res->rail_mv,
        (unsigned)res->next_stage,
        (unsigned)res->fault_mask,
        res->committed_d2_count,
        res->entropy_rj_total,
        prev_hex
    );
    if (plen <= 0 || (size_t)plen >= sizeof(payload)) {
        return -1;
    }

    rosetta_sha256_bytes((const uint8_t *)payload, (size_t)plen, digest);
    rosetta_hex_encode32(digest, entry_hex);

    llen = snprintf(line, sizeof(line), "%s|hash=%s\n", payload, entry_hex);
    if (llen <= 0 || (size_t)llen >= sizeof(line)) {
        return -1;
    }

    fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) {
        return -1;
    }
    written = write(fd, line, (size_t)llen);
    if (written != (ssize_t)llen) {
        (void)close(fd);
        return -1;
    }
    if (fsync(fd) != 0) {
        (void)close(fd);
        return -1;
    }
    if (close(fd) != 0) {
        return -1;
    }

    memcpy(tip->prev_hash, tip->entry_hash, 32U);
    memcpy(tip->entry_hash, digest, 32U);
    tip->seq = next_seq;
    return 0;
}

int rosetta_wal_verify_file(const char *path, uint64_t *records_out) {
    FILE *fp;
    char buf[512];
    char expected_prev[65];
    uint64_t expected_seq = 1ULL;
    uint8_t zero_hash[32];

    if (path == NULL) {
        return -1;
    }
    memset(zero_hash, 0, sizeof(zero_hash));
    rosetta_hex_encode32(zero_hash, expected_prev);

    fp = fopen(path, "r");
    if (fp == NULL) {
        return -1;
    }

    while (fgets(buf, (int)sizeof(buf), fp) != NULL) {
        size_t len = strlen(buf);
        char *hash_sep;
        char *prev_sep;
        char *endptr = NULL;
        unsigned long long parsed_ull = 0ULL;
        uint8_t computed[32];
        char computed_hex[65];

        /* Reject overlong or torn lines missing newline before EOF */
        if (len == sizeof(buf) - 1U && buf[len - 1U] != '\n') {
            (void)fclose(fp);
            return -1;
        }
        while (len > 0U && (buf[len - 1U] == '\n' || buf[len - 1U] == '\r')) {
            buf[--len] = '\0';
        }
        if (len == 0U) {
            continue;
        }
        hash_sep = strstr(buf, "|hash=");
        if (hash_sep == NULL || !is_lower_hex64(hash_sep + 6)) {
            (void)fclose(fp);
            return -1;
        }
        *hash_sep = '\0';

        if (strncmp(buf, "seq=", 4U) != 0 || buf[4] < '0' || buf[4] > '9') {
            (void)fclose(fp);
            return -1;
        }
        errno = 0;
        parsed_ull = strtoull(buf + 4, &endptr, 10);
        if (errno != 0 || endptr == NULL || *endptr != '|' || (uint64_t)parsed_ull != expected_seq) {
            (void)fclose(fp);
            return -1;
        }

        prev_sep = strstr(buf, "|prev=");
        if (prev_sep == NULL
            || strncmp(prev_sep + 6, expected_prev, 64U) != 0
            || prev_sep[6U + 64U] != '\0') {
            (void)fclose(fp);
            return -1;
        }
        rosetta_sha256_bytes((const uint8_t *)buf, strlen(buf), computed);
        rosetta_hex_encode32(computed, computed_hex);
        if (strcmp(computed_hex, hash_sep + 6) != 0) {
            (void)fclose(fp);
            return -1;
        }
        memcpy(expected_prev, computed_hex, 65U);
        expected_seq += 1ULL;
    }

    (void)fclose(fp);
    if (records_out != NULL) {
        *records_out = expected_seq - 1ULL;
    }
    return 0;
}
