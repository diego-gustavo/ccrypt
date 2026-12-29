#include "pipeline.h"

#include "compress.h"
#include "crypto.h"

int pipeline_stub(void)
{
    return compress_stub() | crypto_stub();
}
