#include "crypto.h"

#include <openssl/crypto.h>

int crypto_stub(void)
{
    return OpenSSL_version_num() != 0 ? 0 : -1;
}
