#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include "crypto.h"

#include <stdio.h>
#include <string.h>

#include <openssl/crypto.h>

#ifdef _WIN32
#include <conio.h>
#include <io.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

void crypto_cleanse(void *buf, size_t n)
{
    if (buf != NULL && n > 0) {
        OPENSSL_cleanse(buf, n);
    }
}

#ifdef _WIN32
static int stdin_is_tty(void)
{
    return _isatty(_fileno(stdin));
}

static int read_hidden_line(char *buf, size_t cap)
{
    size_t n = 0;
    int c;

    if (cap == 0) {
        return CRYPTO_ERR;
    }
    for (;;) {
        c = _getch();
        if (c == '\r' || c == '\n') {
            break;
        }
        if (c == 3) {
            crypto_cleanse(buf, cap);
            return CRYPTO_ERR;
        }
        if (c == '\b' || c == 127) {
            if (n > 0) {
                n--;
            }
            continue;
        }
        if (c == 0 || c == 224) {
            (void)_getch();
            continue;
        }
        if (n + 1 < cap) {
            buf[n++] = (char)c;
        }
    }
    buf[n] = '\0';
    fputc('\n', stderr);
    return CRYPTO_OK;
}
#else
static int stdin_is_tty(void)
{
    return isatty(STDIN_FILENO);
}

static int read_hidden_line(char *buf, size_t cap)
{
    struct termios oldt;
    struct termios newt;
    int rc;

    if (tcgetattr(STDIN_FILENO, &oldt) != 0) {
        return CRYPTO_ERR;
    }
    newt = oldt;
    newt.c_lflag &= (tcflag_t)~ECHO;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &newt) != 0) {
        return CRYPTO_ERR;
    }

    rc = CRYPTO_ERR;
    if (fgets(buf, (int)cap, stdin) != NULL) {
        size_t n = strlen(buf);
        if (n > 0 && buf[n - 1] == '\n') {
            buf[n - 1] = '\0';
            rc = CRYPTO_OK;
        } else if (n + 1 < cap) {
            rc = CRYPTO_OK;
        }
    }

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldt);
    fputc('\n', stderr);
    return rc;
}
#endif

int crypto_read_password(char *buf, size_t cap, int confirm)
{
    char again[256];
    int rc;

    if (buf == NULL || cap < 2) {
        return CRYPTO_ERR;
    }
    if (!stdin_is_tty()) {
        fputs("ccrypt: stdin nao e um terminal; use -p\n", stderr);
        return CRYPTO_ERR;
    }

    fputs("senha: ", stderr);
    fflush(stderr);
    rc = read_hidden_line(buf, cap);
    if (rc != CRYPTO_OK) {
        crypto_cleanse(buf, cap);
        return CRYPTO_ERR;
    }
    if (buf[0] == '\0') {
        fputs("ccrypt: senha vazia\n", stderr);
        crypto_cleanse(buf, cap);
        return CRYPTO_ERR;
    }

    if (!confirm) {
        return CRYPTO_OK;
    }

    fputs("confirme a senha: ", stderr);
    fflush(stderr);
    rc = read_hidden_line(again, sizeof(again));
    if (rc != CRYPTO_OK || strcmp(buf, again) != 0) {
        fputs("ccrypt: senhas nao conferem\n", stderr);
        crypto_cleanse(buf, cap);
        crypto_cleanse(again, sizeof(again));
        return CRYPTO_ERR;
    }
    crypto_cleanse(again, sizeof(again));
    return CRYPTO_OK;
}

int crypto_stub(void)
{
    return 0;
}
