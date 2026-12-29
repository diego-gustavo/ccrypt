#include "pipeline.h"

#include "cli.h"
#include "compress.h"
#include "crypto.h"
#include "format.h"
#include "io.h"

int pipeline_stub(void)
{
    return cli_stub() | format_stub() | compress_stub() | crypto_stub() | io_stub();
}
