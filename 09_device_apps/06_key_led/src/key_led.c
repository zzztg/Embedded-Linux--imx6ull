#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

/* The code for User1 observed in the board's previous exercise. */
enum { USER1_CODE = 2, WAIT_MS = 10000 };

static int set_led(const char *path, int on)
{
    int fd = open(path, O_WRONLY);
    if (fd == -1) {
        perror(path);
        return 1;
    }

    const char value[] = { on ? '1' : '0', '\n' };
    ssize_t count;
    do {
        count = write(fd, value, sizeof(value));
    } while (count == -1 && errno == EINTR);

    int result = 0;
    if (count == -1) {
        perror("write GPIO value");
        result = 1;
    } else if (count != (ssize_t)sizeof(value)) {
        fprintf(stderr, "Expected to write %zu bytes, wrote %zd\n", sizeof(value), count);
        result = 1;
    }
    if (close(fd) == -1) {
        perror("close GPIO value");
        result = 1;
    }
    return result;
}

static int wait_for_click(int fd, const char *led_path)
{
    struct pollfd input = { .fd = fd, .events = POLLIN };
    int pressed = 0;

    for (;;) {
        int ready = poll(&input, 1, WAIT_MS);
        if (ready == 0) {
            printf("No input for %d ms. Ending the experiment.\n", WAIT_MS);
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
        if (event.type != EV_KEY || event.code != USER1_CODE) {
            continue;
        }

        if (event.value == 1 && !pressed) {
            if (set_led(led_path, 1) != 0) {
                return 1;
            }
            pressed = 1;
            puts("User1 pressed (value=1), wrote GPIO 1.");
            fflush(stdout);
        } else if (event.value == 0 && pressed) {
            puts("User1 released (value=0).");
            return 0;
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input-device-path> <active-low-gpio-value-path>\n",
                argv[0]);
        return 2;
    }

    int fd = open(argv[1], O_RDONLY | O_NONBLOCK);
    if (fd == -1) {
        perror(argv[1]);
        return 1;
    }

    int result = set_led(argv[2], 0);
    if (result == 0) {
        puts("LED off. Press and release User1.");
        fflush(stdout);
        result = wait_for_click(fd, argv[2]);
        if (set_led(argv[2], 0) != 0) {
            result = 1;
        } else {
            puts("Wrote GPIO 0. LED off.");
        }
    }
    if (close(fd) == -1) {
        perror("close input device");
        return 1;
    }
    return result;
}
