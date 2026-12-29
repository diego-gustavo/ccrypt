#ifndef CCRYPT_CRYPTO_H
#define CCRYPT_CRYPTO_H

#include <stddef.h>

enum {
    CRYPTO_OK = 0,
    CRYPTO_ERR = -1
};

int crypto_read_password(char *buf, size_t cap, int confirm);
void crypto_cleanse(void *buf, size_t n);
int crypto_stub(void);

#endif
