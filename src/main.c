#include "cli.h"
#include "crypto.h"
#include "io.h"

#include <stdio.h>
#include <string.h>

static int resolve_output(const CliArgs *args, char *buf, size_t cap, const char **out)
{
    if (args->output != NULL) {
        *out = args->output;
        return 0;
    }
    if (cli_default_output(args->cmd, args->input, buf, cap) != 0) {
        fputs("ccrypt: informe a saida com -o\n", stderr);
        return -1;
    }
    *out = buf;
    return 0;
}

int main(int argc, char **argv)
{
    CliArgs args;
    char default_out[4096];
    const char *output = NULL;
    char password[256];

    memset(password, 0, sizeof(password));

    if (cli_parse(argc, argv, &args) != CLI_OK) {
        cli_print_help(stderr);
        return 1;
    }
    if (args.cmd == CLI_CMD_HELP) {
        cli_print_help(stdout);
        return 0;
    }

    if (resolve_output(&args, default_out, sizeof(default_out), &output) != 0) {
        return 1;
    }
    if (io_check_overwrite(output, args.force) != 0) {
        fprintf(stderr, "ccrypt: destino ja existe: %s\n", output);
        return 1;
    }

    if (cli_needs_password(args.cmd)) {
        if (args.password != NULL) {
            if (args.password[0] == '\0') {
                fputs("ccrypt: senha vazia\n", stderr);
                return 1;
            }
        } else {
            if (crypto_read_password(password, sizeof(password),
                                     cli_confirms_password(args.cmd)) != CRYPTO_OK) {
                crypto_cleanse(password, sizeof(password));
                return 1;
            }
        }
    }

    crypto_cleanse(password, sizeof(password));
    if (args.password != NULL) {
        crypto_cleanse((void *)args.password, strlen(args.password));
    }
    fputs("ccrypt: comandos ainda nao implementados\n", stderr);
    return 1;
}
