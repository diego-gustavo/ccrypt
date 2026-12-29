#include "pipeline.h"

#include <stdio.h>

int main(void)
{
    if (pipeline_stub() != 0) {
        fputs("ccrypt: falha no esqueleto\n", stderr);
        return 1;
    }
    fputs("ccrypt: esqueleto ainda sem comandos\n", stderr);
    return 1;
}
