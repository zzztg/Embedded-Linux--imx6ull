#include <stdio.h>

#include "iio_xyz.h"

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <6-byte scan file>\n", argv[0]);
        return 2;
    }

    FILE *file = fopen(argv[1], "rb");
    if (file == NULL) {
        perror(argv[1]);
        return 1;
    }

    unsigned char frame[FRAME_BYTES];
    size_t count = fread(frame, 1, sizeof frame, file);
    int next = count == sizeof frame ? fgetc(file) : EOF;
    if (ferror(file)) {
        perror(argv[1]);
        fclose(file);
        return 1;
    }
    if (fclose(file) == EOF) {
        perror(argv[1]);
        return 1;
    }
    if (count != sizeof frame) {
        fprintf(stderr, "Expected %zu bytes, got %zu.\n", sizeof frame, count);
        return 1;
    }
    if (next != EOF) {
        fprintf(stderr, "Expected one %zu-byte frame; file has extra data.\n",
                sizeof frame);
        return 1;
    }

    printf("X: raw=%d\n", decode_be16(frame));
    printf("Y: raw=%d\n", decode_be16(frame + 2));
    printf("Z: raw=%d\n", decode_be16(frame + 4));
    return 0;
}
