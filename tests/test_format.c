#include "cli.h"
#include "format.h"
#include "io.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void expect(int cond, const char *msg)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        failures++;
    }
}

static Zcr1Header sample_encrypted(void)
{
    Zcr1Header hdr;
    int i;

    memset(&hdr, 0, sizeof(hdr));
    hdr.flags = (uint8_t)(ZCR1_FLAG_COMPRESSED | ZCR1_FLAG_ENCRYPTED);
    hdr.iterations = 600000u;
    for (i = 0; i < ZCR1_SALT_LEN; i++) {
        hdr.salt[i] = (uint8_t)(i + 1);
    }
    for (i = 0; i < ZCR1_NONCE_LEN; i++) {
        hdr.nonce[i] = (uint8_t)(0xa0 + i);
    }
    hdr.original_size = 123456789ull;
    return hdr;
}

int main(void)
{
    Zcr1Header hdr = sample_encrypted();
    Zcr1Header decoded;
    uint8_t raw[ZCR1_HEADER_SIZE];
    uint8_t bad[ZCR1_HEADER_SIZE];
    char out[64];
    FILE *fp;
    const char *path = "test_format_header.zcr1";
    IoWriter writer;

    expect(zcr1_header_encode(&hdr, raw) == ZCR1_OK, "encode");
    expect(raw[0] == 'Z' && raw[1] == 'C' && raw[2] == 'R' && raw[3] == '1', "magic");
    expect(raw[4] == 1, "version");
    expect(raw[8] == 0x00 && raw[9] == 0x09 && raw[10] == 0x27 && raw[11] == 0xc0,
           "iterations big-endian");
    expect(zcr1_header_decode(raw, &decoded) == ZCR1_OK, "decode");
    expect(decoded.flags == hdr.flags, "flags");
    expect(decoded.iterations == hdr.iterations, "iterations");
    expect(decoded.original_size == hdr.original_size, "size");
    expect(memcmp(decoded.salt, hdr.salt, ZCR1_SALT_LEN) == 0, "salt");
    expect(memcmp(decoded.nonce, hdr.nonce, ZCR1_NONCE_LEN) == 0, "nonce");

    memcpy(bad, raw, ZCR1_HEADER_SIZE);
    bad[0] = 'X';
    expect(zcr1_header_decode(bad, &decoded) == ZCR1_ERR_INVALID, "bad magic");

    memcpy(bad, raw, ZCR1_HEADER_SIZE);
    bad[5] = 0;
    expect(zcr1_header_decode(bad, &decoded) == ZCR1_ERR_INVALID, "empty flags");

    memcpy(bad, raw, ZCR1_HEADER_SIZE);
    bad[8] = 0;
    bad[9] = 0;
    bad[10] = 0;
    bad[11] = 1;
    expect(zcr1_header_decode(bad, &decoded) == ZCR1_ERR_INVALID, "low iterations");

    fp = fopen(path, "wb");
    expect(fp != NULL, "create truncated");
    if (fp != NULL) {
        fwrite(raw, 1, 10, fp);
        fclose(fp);
        fp = fopen(path, "rb");
        expect(fp != NULL, "open truncated");
        if (fp != NULL) {
            expect(zcr1_header_read(fp, &decoded) == ZCR1_ERR_TRUNCATED, "truncated");
            fclose(fp);
        }
        remove(path);
    }

    fp = fopen(path, "wb");
    expect(fp != NULL, "create header file");
    if (fp != NULL) {
        expect(zcr1_header_write(fp, &hdr) == ZCR1_OK, "write header");
        fclose(fp);
        fp = fopen(path, "rb");
        expect(fp != NULL, "open header file");
        if (fp != NULL) {
            expect(zcr1_header_read(fp, &decoded) == ZCR1_OK, "read header");
            fclose(fp);
        }
        remove(path);
    }

    expect(cli_default_output(CLI_CMD_PACK, "doc.txt", out, sizeof(out)) == 0, "pack name");
    expect(strcmp(out, "doc.txt.ccrypt") == 0, "pack suffix");
    expect(cli_default_output(CLI_CMD_COMPRESS, "doc.txt", out, sizeof(out)) == 0, "zz name");
    expect(strcmp(out, "doc.txt.zz") == 0, "zz suffix");
    expect(cli_default_output(CLI_CMD_ENCRYPT, "doc.txt", out, sizeof(out)) == 0, "enc name");
    expect(strcmp(out, "doc.txt.enc") == 0, "enc suffix");
    expect(cli_default_output(CLI_CMD_UNPACK, "doc.txt.ccrypt", out, sizeof(out)) == 0,
           "unpack strip");
    expect(strcmp(out, "doc.txt") == 0, "unpack name");
    expect(cli_default_output(CLI_CMD_UNPACK, "doc.txt", out, sizeof(out)) != 0,
           "unpack needs -o");

    remove("io_overwrite_test.bin");
    fp = fopen("io_overwrite_test.bin", "wb");
    expect(fp != NULL, "seed overwrite");
    if (fp != NULL) {
        fclose(fp);
    }
    expect(io_check_overwrite("io_overwrite_test.bin", 0) != 0, "refuse overwrite");
    expect(io_check_overwrite("io_overwrite_test.bin", 1) == 0, "force overwrite");
    expect(io_writer_open(&writer, "io_writer_out.bin", 0) == 0, "writer open");
    if (writer.fp != NULL) {
        char tmp_copy[256];
        snprintf(tmp_copy, sizeof(tmp_copy), "%s", writer.tmp_path);
        fwrite("abc", 1, 3, writer.fp);
        expect(io_path_exists(tmp_copy), "temp in same dir");
        expect(io_writer_commit(&writer) == 0, "writer commit");
        expect(io_path_exists("io_writer_out.bin"), "renamed output");
        expect(!io_path_exists(tmp_copy), "temp gone");
    }
    remove("io_overwrite_test.bin");
    remove("io_writer_out.bin");

    if (failures != 0) {
        fprintf(stderr, "%d checks failed\n", failures);
        return 1;
    }
    return 0;
}
