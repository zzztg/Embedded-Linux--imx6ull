#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

#include "iio_xyz.h"

enum { TARGET_FRAMES = 5, WAIT_MS = 2000 };

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <IIO character device>\n", argv[0]);
        return 2;
    }

    int fd = open(argv[1], O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        perror(argv[1]);
        return 1;
    }

    struct pollfd source = { .fd = fd, .events = POLLIN };
    unsigned char data[TARGET_FRAMES * FRAME_BYTES];
    size_t frames = 0;
    while (frames < TARGET_FRAMES) {
        int ready;
        do {
            ready = poll(&source, 1, WAIT_MS);
        } while (ready < 0 && errno == EINTR);

        if (ready < 0) {
            perror("poll IIO");
            break;
        }
        if (ready == 0) {
            fprintf(stderr, "Timed out waiting for scan %zu.\n", frames + 1);
            break;
        }
        if (!(source.revents & POLLIN)) {
            fprintf(stderr, "Unexpected poll event: 0x%04x\n",
                    (unsigned int)(unsigned short)source.revents);
            break;
        }

        size_t requested = (TARGET_FRAMES - frames) * FRAME_BYTES;
        ssize_t count = read(fd, data, requested);
        if (count < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
                continue;
            perror("read IIO");
            break;
        }
        if (count == 0 || count % FRAME_BYTES != 0) {
            fprintf(stderr, "Expected whole %d-byte scans, got %zd bytes.\n",
                    FRAME_BYTES, count);
            break;
        }

        size_t scans = (size_t)count / FRAME_BYTES;
        printf("requested=%zu bytes, read=%zd bytes, scans=%zu\n",
               requested, count, scans);
        for (size_t i = 0; i < scans; ++i) {
            const unsigned char *frame = data + i * FRAME_BYTES;
            printf("scan %zu: X=%d Y=%d Z=%d\n", ++frames,
                   decode_be16(frame), decode_be16(frame + 2),
                   decode_be16(frame + 4));
        }
    }

    if (close(fd) < 0) {
        perror("close IIO");
        return 1;
    }
    return frames == TARGET_FRAMES ? 0 : 1;
}
