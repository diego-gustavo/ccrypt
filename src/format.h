#ifndef CCRYPT_FORMAT_H
#define CCRYPT_FORMAT_H

#include <stdint.h>
#include <stdio.h>

#define ZCR1_HEADER_SIZE 48
#define ZCR1_VERSION 1
#define ZCR1_FLAG_COMPRESSED 0x01u
#define ZCR1_FLAG_ENCRYPTED 0x02u
#define ZCR1_SALT_LEN 16
#define ZCR1_NONCE_LEN 12
#define ZCR1_TAG_LEN 16
#define ZCR1_PBKDF2_MIN 100000u
#define ZCR1_PBKDF2_MAX 5000000u

enum {
    ZCR1_OK = 0,
    ZCR1_ERR_IO = -1,
    ZCR1_ERR_TRUNCATED = -2,
    ZCR1_ERR_INVALID = -3
};

typedef struct {
    uint8_t flags;
    uint32_t iterations;
    uint8_t salt[ZCR1_SALT_LEN];
    uint8_t nonce[ZCR1_NONCE_LEN];
    uint64_t original_size;
} Zcr1Header;

int zcr1_header_encode(const Zcr1Header *hdr, uint8_t out[ZCR1_HEADER_SIZE]);
int zcr1_header_decode(const uint8_t in[ZCR1_HEADER_SIZE], Zcr1Header *hdr);
int zcr1_header_write(FILE *fp, const Zcr1Header *hdr);
int zcr1_header_read(FILE *fp, Zcr1Header *hdr);

#endif
