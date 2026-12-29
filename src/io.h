#ifndef CCRYPT_IO_H
#define CCRYPT_IO_H

#include <stdio.h>

typedef struct {
    FILE *fp;
    char *tmp_path;
    char *final_path;
    int force;
    int committed;
} IoWriter;

FILE *io_open_read(const char *path);
int io_file_size(FILE *fp, unsigned long long *size_out);
int io_path_exists(const char *path);
int io_check_overwrite(const char *path, int force);
int io_writer_open(IoWriter *w, const char *final_path, int force);
int io_writer_commit(IoWriter *w);
void io_writer_abort(IoWriter *w);

#endif
