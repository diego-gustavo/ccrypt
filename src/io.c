#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static char *io_strdup(const char *s)
{
    size_t n;
    char *out;

    if (s == NULL) {
        return NULL;
    }
    n = strlen(s) + 1;
    out = malloc(n);
    if (out != NULL) {
        memcpy(out, s, n);
    }
    return out;
}

static int io_dirname_len(const char *path)
{
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *bslash = strrchr(path, '\\');
    if (bslash != NULL && (slash == NULL || bslash > slash)) {
        slash = bslash;
    }
#endif
    if (slash == NULL) {
        return 0;
    }
    return (int)(slash - path + 1);
}

FILE *io_open_read(const char *path)
{
    if (path == NULL) {
        return NULL;
    }
    return fopen(path, "rb");
}

int io_file_size(FILE *fp, unsigned long long *size_out)
{
#ifdef _WIN32
    __int64 pos;
    __int64 size;
#else
    off_t pos;
    off_t size;
#endif

    if (fp == NULL || size_out == NULL) {
        return -1;
    }
#ifdef _WIN32
    pos = _ftelli64(fp);
    if (pos < 0 || _fseeki64(fp, 0, SEEK_END) != 0) {
        return -1;
    }
    size = _ftelli64(fp);
    if (size < 0 || _fseeki64(fp, pos, SEEK_SET) != 0) {
        return -1;
    }
#else
    pos = ftello(fp);
    if (pos < 0 || fseeko(fp, 0, SEEK_END) != 0) {
        return -1;
    }
    size = ftello(fp);
    if (size < 0 || fseeko(fp, pos, SEEK_SET) != 0) {
        return -1;
    }
#endif
    *size_out = (unsigned long long)size;
    return 0;
}

int io_path_exists(const char *path)
{
#ifdef _WIN32
    DWORD attr;
    if (path == NULL) {
        return 0;
    }
    attr = GetFileAttributesA(path);
    return attr != INVALID_FILE_ATTRIBUTES;
#else
    struct stat st;
    if (path == NULL) {
        return 0;
    }
    return stat(path, &st) == 0;
#endif
}

int io_check_overwrite(const char *path, int force)
{
    if (path == NULL) {
        return -1;
    }
    if (!force && io_path_exists(path)) {
        return -1;
    }
    return 0;
}

static FILE *io_create_tmp(const char *final_path, char **tmp_path_out)
{
    int dir_len;
    int attempt;
    size_t cap;
    char *tmp;
    int fd;
    FILE *fp;

    dir_len = io_dirname_len(final_path);
    cap = (size_t)dir_len + 64;
    tmp = malloc(cap);
    if (tmp == NULL) {
        return NULL;
    }

    for (attempt = 0; attempt < 64; attempt++) {
#ifdef _WIN32
        int pid = _getpid();
        snprintf(tmp, cap, "%.*s.ccrypt-tmp-%d-%d", dir_len, final_path, pid, attempt);
        fd = _open(tmp, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
        if (fd < 0) {
            continue;
        }
        fp = _fdopen(fd, "wb");
#else
        int pid = (int)getpid();
        snprintf(tmp, cap, "%.*s.ccrypt-tmp-%d-%d", dir_len, final_path, pid, attempt);
        fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (fd < 0) {
            continue;
        }
        fp = fdopen(fd, "wb");
#endif
        if (fp == NULL) {
#ifdef _WIN32
            _close(fd);
            _unlink(tmp);
#else
            close(fd);
            unlink(tmp);
#endif
            free(tmp);
            return NULL;
        }
        *tmp_path_out = tmp;
        return fp;
    }

    free(tmp);
    return NULL;
}

int io_writer_open(IoWriter *w, const char *final_path, int force)
{
    if (w == NULL || final_path == NULL) {
        return -1;
    }
    memset(w, 0, sizeof(*w));
    if (io_check_overwrite(final_path, force) != 0) {
        return -1;
    }

    w->final_path = io_strdup(final_path);
    if (w->final_path == NULL) {
        return -1;
    }
    w->force = force;
    w->fp = io_create_tmp(final_path, &w->tmp_path);
    if (w->fp == NULL) {
        free(w->final_path);
        memset(w, 0, sizeof(*w));
        return -1;
    }
    return 0;
}

static int io_sync_file(FILE *fp)
{
    int fd;

    if (fflush(fp) != 0) {
        return -1;
    }
#ifdef _WIN32
    fd = _fileno(fp);
    return _commit(fd);
#else
    fd = fileno(fp);
    return fsync(fd);
#endif
}

static int io_replace(const char *tmp_path, const char *final_path, int force)
{
#ifdef _WIN32
    if (force && io_path_exists(final_path)) {
        if (!DeleteFileA(final_path) && GetLastError() != ERROR_FILE_NOT_FOUND) {
            return -1;
        }
    }
    if (!MoveFileA(tmp_path, final_path)) {
        return -1;
    }
    return 0;
#else
    if (!force && io_path_exists(final_path)) {
        return -1;
    }
    if (rename(tmp_path, final_path) != 0) {
        return -1;
    }
    return 0;
#endif
}

int io_writer_commit(IoWriter *w)
{
    if (w == NULL || w->fp == NULL || w->tmp_path == NULL || w->final_path == NULL) {
        return -1;
    }
    if (io_sync_file(w->fp) != 0) {
        io_writer_abort(w);
        return -1;
    }
    if (fclose(w->fp) != 0) {
        w->fp = NULL;
        io_writer_abort(w);
        return -1;
    }
    w->fp = NULL;

    if (io_replace(w->tmp_path, w->final_path, w->force) != 0) {
        io_writer_abort(w);
        return -1;
    }

    free(w->tmp_path);
    free(w->final_path);
    memset(w, 0, sizeof(*w));
    w->committed = 1;
    return 0;
}

void io_writer_abort(IoWriter *w)
{
    if (w == NULL) {
        return;
    }
    if (w->fp != NULL) {
        fclose(w->fp);
        w->fp = NULL;
    }
    if (w->tmp_path != NULL) {
#ifdef _WIN32
        _unlink(w->tmp_path);
#else
        unlink(w->tmp_path);
#endif
        free(w->tmp_path);
        w->tmp_path = NULL;
    }
    free(w->final_path);
    w->final_path = NULL;
}
