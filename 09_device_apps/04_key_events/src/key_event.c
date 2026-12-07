#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <unistd.h>

static int wait_for_press_release(int fd)
{
    int pressed_code = -1;
    for (;;) {
        struct input_event event;
        ssize_t count = read(fd, &event, sizeof(event));
        if (count == -1) {
            if (errno == EINTR) {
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
        if (event.type != EV_KEY) {
            continue;
        }

        if (pressed_code == -1 && event.value == 1) {
            pressed_code = event.code;
            printf("EV_KEY code=%d value=1 (pressed)\n", pressed_code);
            fflush(stdout);
        } else if (pressed_code == event.code && event.value == 0) {
            printf("EV_KEY code=%d value=0 (released)\n", pressed_code);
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

    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        perror(argv[1]);
        return 1;
    }
    printf("Reading %s. Press and release one user button.\n", argv[1]);
    fflush(stdout);

    int result = wait_for_press_release(fd);
    if (close(fd) == -1) {
        perror("close input device");
        return 1;
    }
    return result;
}
