#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

#include "iio_capture.h"

enum { FRAME_BYTES = 6, TARGET_FRAMES = 5, WAIT_MS = 2000 };
static volatile sig_atomic_t stop_signal;

static void request_stop(int signal_number)
{
    stop_signal = signal_number;
}

static int decode_be16(const unsigned char *bytes)
{
    unsigned int word = ((unsigned int)bytes[0] << 8) | bytes[1];
    if (word & 0x8000u)
        return (int)word - 0x10000;
    return (int)word;
}

static int read_scans(void)
{
    int fd = open(IIO_NODE, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        perror(IIO_NODE);
        return 1;
    }

    struct pollfd source = { .fd = fd, .events = POLLIN };
    unsigned char data[TARGET_FRAMES * FRAME_BYTES];
    size_t frames = 0;
    while (frames < TARGET_FRAMES && !stop_signal) {
        int ready;
        do {
            ready = poll(&source, 1, WAIT_MS);
        } while (ready < 0 && errno == EINTR && !stop_signal);

        if (stop_signal)
            break;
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

int main(int argc, char **argv)
{
    if (argc != 1) {
        fprintf(stderr, "Usage: %s\n", argv[0]);
        return 2;
    }

    struct sigaction action = { .sa_handler = request_stop };
    if (sigemptyset(&action.sa_mask) < 0 ||
        sigaction(SIGINT, &action, NULL) < 0 ||
        sigaction(SIGTERM, &action, NULL) < 0 ||
        sigaction(SIGHUP, &action, NULL) < 0) {
        perror("install stop handlers");
        return 1;
    }

    struct iio_capture capture = {0};
    int result = 1;
    if (!stop_signal && iio_capture_start(&capture) == 0 && !stop_signal)
        result = read_scans();
    if (iio_capture_stop(&capture) < 0) {
        fprintf(stderr, "Failed to restore all IIO settings.\n");
        return 1;
    }
    return stop_signal ? 128 + stop_signal : result;
}
