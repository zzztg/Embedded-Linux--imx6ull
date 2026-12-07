#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define BRIGHTNESS_PATH "/sys/class/leds/mmc0::/brightness"

int main(int argc, char *argv[])
{
    if (argc != 2 || (strcmp(argv[1], "0") != 0 && strcmp(argv[1], "1") != 0)) {
        fprintf(stderr, "Usage: %s 0|1\n", argv[0]);
        return 2;
    }

    int fd = open(BRIGHTNESS_PATH, O_WRONLY);
    if (fd == -1) {
        perror("open " BRIGHTNESS_PATH);
        return 1;
    }

    /* The LED attribute accepts a textual number. */
    const char value[] = { argv[1][0], '\n' };
    ssize_t written;
    do {
        written = write(fd, value, sizeof(value));
    } while (written == -1 && errno == EINTR);

    int result = 0;
    if (written == -1) {
        perror("write brightness");
        result = 1;
    } else if ((size_t)written != sizeof(value)) {
        fprintf(stderr, "short write: %zd of %zu bytes\n", written, sizeof(value));
        result = 1;
    }
    if (close(fd) == -1) {
        perror("close brightness");
        result = 1;
    }

    if (result == 0) {
        printf("wrote %zu bytes: brightness=%c\n", sizeof(value), value[0]);
    }
    return result;
}
