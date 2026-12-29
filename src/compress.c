#include "compress.h"

#include <zlib.h>

int compress_stub(void)
{
    return zlibVersion() != 0 ? 0 : -1;
}
