#ifndef CCRYPT_CLI_H
#define CCRYPT_CLI_H

#include <stdio.h>

enum {
    CLI_OK = 0,
    CLI_ERR_USAGE = 1
};

typedef enum {
    CLI_CMD_NONE = 0,
    CLI_CMD_HELP,
    CLI_CMD_PACK,
    CLI_CMD_UNPACK,
    CLI_CMD_COMPRESS,
    CLI_CMD_DECOMPRESS,
    CLI_CMD_ENCRYPT,
    CLI_CMD_DECRYPT
} CliCommand;

typedef struct {
    CliCommand cmd;
    const char *input;
    const char *output;
    const char *password;
    int force;
} CliArgs;

int cli_parse(int argc, char **argv, CliArgs *args);
void cli_print_help(FILE *fp);
int cli_default_output(CliCommand cmd, const char *input, char *buf, size_t cap);
int cli_needs_password(CliCommand cmd);
int cli_confirms_password(CliCommand cmd);

#endif
