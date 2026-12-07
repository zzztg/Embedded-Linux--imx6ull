#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

enum { WAIT_MS = 5000 };

static int wait_for_press(int fd)
{
    struct pollfd input = { .fd = fd, .events = POLLIN };
    for (;;) {
        int ready = poll(&input, 1, WAIT_MS);
        if (ready == 0) {
            printf("poll: return=0, timeout after %d ms without input\n", WAIT_MS);
            return 0;
        }
        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll input");
            return 1;
        }
        if (input.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fprintf(stderr, "Input device unavailable (revents=0x%x)\n",
                    (unsigned int)input.revents);
            return 1;
        }
        if (!(input.revents & POLLIN)) {
            continue;
        }

        struct input_event event;
        ssize_t count = read(fd, &event, sizeof(event));
        if (count == -1) {
            if (errno == EINTR || errno == EAGAIN) {
                continue;
            }
            perror("read input event");
            return 1;
        }
        if (count != (ssize_t)sizeof(event)) {
            fprintf(stderr, "Expected one input event, read %zd bytes\n", count);
            return 1;
        }
        if (event.type == EV_SYN && event.code == SYN_DROPPED) {
            fprintf(stderr, "Input events were lost. Run the experiment again.\n");
            return 1;
        }
        if (event.type == EV_KEY && event.value == 1) {
            printf("poll: return=%d, revents includes POLLIN\n", ready);
            printf("EV_KEY code=%u value=1 (pressed)\n", (unsigned int)event.code);
            return 0;
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input-device-path>\n", argv[0]);
        return 2;
    }

    int fd = open(argv[1], O_RDONLY | O_NONBLOCK);
    if (fd == -1) {
        perror(argv[1]);
        return 1;
    }
    printf("Waiting for a key press on %s (%d ms per poll).\n", argv[1], WAIT_MS);
    fflush(stdout);

    int result = wait_for_press(fd);
    if (close(fd) == -1) {
        perror("close input device");
        return 1;
    }
    return result;
}
