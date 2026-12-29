#include "format.h"

#include <stdio.h>

int main(void)
{
    if (format_stub() != 0) {
        fputs("FAIL: format stub\n", stderr);
        return 1;
    }
    return 0;
}
