#include "cli.h"

#include <string.h>

static int ends_with(const char *s, const char *suffix)
{
    size_t n;
    size_t m;

    if (s == NULL || suffix == NULL) {
        return 0;
    }
    n = strlen(s);
    m = strlen(suffix);
    if (n < m) {
        return 0;
    }
    return memcmp(s + n - m, suffix, m) == 0;
}

static CliCommand parse_command(const char *name)
{
    if (strcmp(name, "help") == 0) {
        return CLI_CMD_HELP;
    }
    if (strcmp(name, "pack") == 0) {
        return CLI_CMD_PACK;
    }
    if (strcmp(name, "unpack") == 0) {
        return CLI_CMD_UNPACK;
    }
    if (strcmp(name, "compress") == 0) {
        return CLI_CMD_COMPRESS;
    }
    if (strcmp(name, "decompress") == 0) {
        return CLI_CMD_DECOMPRESS;
    }
    if (strcmp(name, "encrypt") == 0) {
        return CLI_CMD_ENCRYPT;
    }
    if (strcmp(name, "decrypt") == 0) {
        return CLI_CMD_DECRYPT;
    }
    return CLI_CMD_NONE;
}

int cli_needs_password(CliCommand cmd)
{
    return cmd == CLI_CMD_PACK || cmd == CLI_CMD_UNPACK ||
           cmd == CLI_CMD_ENCRYPT || cmd == CLI_CMD_DECRYPT;
}

int cli_confirms_password(CliCommand cmd)
{
    return cmd == CLI_CMD_PACK || cmd == CLI_CMD_ENCRYPT;
}

void cli_print_help(FILE *fp)
{
    fputs(
        "uso:\n"
        "  ccrypt pack       <entrada> [-o saida] [-f] [-p senha]\n"
        "  ccrypt unpack     <entrada> [-o saida] [-f] [-p senha]\n"
        "  ccrypt compress   <entrada> [-o saida] [-f]\n"
        "  ccrypt decompress <entrada> [-o saida] [-f]\n"
        "  ccrypt encrypt    <entrada> [-o saida] [-f] [-p senha]\n"
        "  ccrypt decrypt    <entrada> [-o saida] [-f] [-p senha]\n"
        "  ccrypt help\n"
        "\n"
        "  -o saida   arquivo de saida\n"
        "  -f         sobrescreve o destino se ele existir\n"
        "  -p senha   senha para testes/scripts; o uso normal pede no terminal\n",
        fp);
}

int cli_parse(int argc, char **argv, CliArgs *args)
{
    int i;

    if (args == NULL) {
        return CLI_ERR_USAGE;
    }
    memset(args, 0, sizeof(*args));

    if (argc < 2 || argv == NULL) {
        return CLI_ERR_USAGE;
    }

    args->cmd = parse_command(argv[1]);
    if (args->cmd == CLI_CMD_NONE) {
        return CLI_ERR_USAGE;
    }
    if (args->cmd == CLI_CMD_HELP) {
        return argc == 2 ? CLI_OK : CLI_ERR_USAGE;
    }

    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0) {
            args->force = 1;
        } else if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 >= argc || args->output != NULL) {
                return CLI_ERR_USAGE;
            }
            args->output = argv[++i];
        } else if (strcmp(argv[i], "-p") == 0) {
            if (i + 1 >= argc || args->password != NULL) {
                return CLI_ERR_USAGE;
            }
            if (!cli_needs_password(args->cmd)) {
                return CLI_ERR_USAGE;
            }
            args->password = argv[++i];
        } else if (argv[i][0] == '-') {
            return CLI_ERR_USAGE;
        } else if (args->input == NULL) {
            args->input = argv[i];
        } else {
            return CLI_ERR_USAGE;
        }
    }

    if (args->input == NULL) {
        return CLI_ERR_USAGE;
    }
    return CLI_OK;
}

int cli_default_output(CliCommand cmd, const char *input, char *buf, size_t cap)
{
    const char *suffix = NULL;
    size_t n;
    size_t m;

    if (input == NULL || buf == NULL || cap == 0) {
        return -1;
    }

    switch (cmd) {
    case CLI_CMD_PACK:
        suffix = ".ccrypt";
        break;
    case CLI_CMD_COMPRESS:
        suffix = ".zz";
        break;
    case CLI_CMD_ENCRYPT:
        suffix = ".enc";
        break;
    case CLI_CMD_UNPACK:
        suffix = ".ccrypt";
        break;
    case CLI_CMD_DECOMPRESS:
        suffix = ".zz";
        break;
    case CLI_CMD_DECRYPT:
        suffix = ".enc";
        break;
    default:
        return -1;
    }

    n = strlen(input);
    m = strlen(suffix);

    if (cmd == CLI_CMD_PACK || cmd == CLI_CMD_COMPRESS || cmd == CLI_CMD_ENCRYPT) {
        if (n + m + 1 > cap) {
            return -1;
        }
        memcpy(buf, input, n);
        memcpy(buf + n, suffix, m + 1);
        return 0;
    }

    if (!ends_with(input, suffix) || n == m) {
        return -1;
    }
    if (n - m + 1 > cap) {
        return -1;
    }
    memcpy(buf, input, n - m);
    buf[n - m] = '\0';
    return 0;
}
