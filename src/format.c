#include "format.h"

#include <string.h>

static void put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void put_be64(uint8_t *p, uint64_t v)
{
    p[0] = (uint8_t)(v >> 56);
    p[1] = (uint8_t)(v >> 48);
    p[2] = (uint8_t)(v >> 40);
    p[3] = (uint8_t)(v >> 32);
    p[4] = (uint8_t)(v >> 24);
    p[5] = (uint8_t)(v >> 16);
    p[6] = (uint8_t)(v >> 8);
    p[7] = (uint8_t)v;
}

static uint32_t get_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint64_t get_be64(const uint8_t *p)
{
    return ((uint64_t)p[0] << 56) | ((uint64_t)p[1] << 48) |
           ((uint64_t)p[2] << 40) | ((uint64_t)p[3] << 32) |
           ((uint64_t)p[4] << 24) | ((uint64_t)p[5] << 16) |
           ((uint64_t)p[6] << 8) | (uint64_t)p[7];
}

static int header_valid(const Zcr1Header *hdr)
{
    uint8_t allowed = (uint8_t)(ZCR1_FLAG_COMPRESSED | ZCR1_FLAG_ENCRYPTED);
    int encrypted;
    int i;

    if (hdr->flags == 0 || (hdr->flags & (uint8_t)~allowed) != 0) {
        return 0;
    }

    encrypted = (hdr->flags & ZCR1_FLAG_ENCRYPTED) != 0;
    if (encrypted) {
        if (hdr->iterations < ZCR1_PBKDF2_MIN || hdr->iterations > ZCR1_PBKDF2_MAX) {
            return 0;
        }
    } else {
        if (hdr->iterations != 0) {
            return 0;
        }
        for (i = 0; i < ZCR1_SALT_LEN; i++) {
            if (hdr->salt[i] != 0) {
                return 0;
            }
        }
        for (i = 0; i < ZCR1_NONCE_LEN; i++) {
            if (hdr->nonce[i] != 0) {
                return 0;
            }
        }
    }
    return 1;
}

int zcr1_header_encode(const Zcr1Header *hdr, uint8_t out[ZCR1_HEADER_SIZE])
{
    if (hdr == NULL || out == NULL || !header_valid(hdr)) {
        return ZCR1_ERR_INVALID;
    }

    memset(out, 0, ZCR1_HEADER_SIZE);
    out[0] = 'Z';
    out[1] = 'C';
    out[2] = 'R';
    out[3] = '1';
    out[4] = ZCR1_VERSION;
    out[5] = hdr->flags;
    put_be32(out + 8, hdr->iterations);
    memcpy(out + 12, hdr->salt, ZCR1_SALT_LEN);
    memcpy(out + 28, hdr->nonce, ZCR1_NONCE_LEN);
    put_be64(out + 40, hdr->original_size);
    return ZCR1_OK;
}

int zcr1_header_decode(const uint8_t in[ZCR1_HEADER_SIZE], Zcr1Header *hdr)
{
    if (in == NULL || hdr == NULL) {
        return ZCR1_ERR_INVALID;
    }
    if (in[0] != 'Z' || in[1] != 'C' || in[2] != 'R' || in[3] != '1') {
        return ZCR1_ERR_INVALID;
    }
    if (in[4] != ZCR1_VERSION) {
        return ZCR1_ERR_INVALID;
    }
    if (in[6] != 0 || in[7] != 0) {
        return ZCR1_ERR_INVALID;
    }

    memset(hdr, 0, sizeof(*hdr));
    hdr->flags = in[5];
    hdr->iterations = get_be32(in + 8);
    memcpy(hdr->salt, in + 12, ZCR1_SALT_LEN);
    memcpy(hdr->nonce, in + 28, ZCR1_NONCE_LEN);
    hdr->original_size = get_be64(in + 40);

    if (!header_valid(hdr)) {
        return ZCR1_ERR_INVALID;
    }
    return ZCR1_OK;
}

int zcr1_header_write(FILE *fp, const Zcr1Header *hdr)
{
    uint8_t buf[ZCR1_HEADER_SIZE];
    int rc;

    if (fp == NULL) {
        return ZCR1_ERR_IO;
    }
    rc = zcr1_header_encode(hdr, buf);
    if (rc != ZCR1_OK) {
        return rc;
    }
    if (fwrite(buf, 1, ZCR1_HEADER_SIZE, fp) != ZCR1_HEADER_SIZE) {
        return ZCR1_ERR_IO;
    }
    return ZCR1_OK;
}

int zcr1_header_read(FILE *fp, Zcr1Header *hdr)
{
    uint8_t buf[ZCR1_HEADER_SIZE];
    size_t n;

    if (fp == NULL || hdr == NULL) {
        return ZCR1_ERR_IO;
    }
    n = fread(buf, 1, ZCR1_HEADER_SIZE, fp);
    if (n != ZCR1_HEADER_SIZE) {
        return ferror(fp) ? ZCR1_ERR_IO : ZCR1_ERR_TRUNCATED;
    }
    return zcr1_header_decode(buf, hdr);
}
