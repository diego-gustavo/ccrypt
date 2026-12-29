#include "pipeline.h"

#include <stdio.h>

int main(void)
{
    if (pipeline_stub() != 0) {
        fputs("FAIL: pipeline stub\n", stderr);
        return 1;
    }
    return 0;
}
