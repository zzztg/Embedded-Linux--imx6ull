#define _DEFAULT_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

enum { IDLE_TIMEOUT_MS = 3000 };

static int wait_ready(int fd, short event)
{
    struct pollfd pfd = { .fd = fd, .events = event };
    int rc;

    do {
        rc = poll(&pfd, 1, IDLE_TIMEOUT_MS);
    } while (rc < 0 && errno == EINTR);

    if (rc == 0) {
        errno = ETIMEDOUT;
        return -1;
    }
    if (rc < 0)
        return -1;
    if (pfd.revents & event)
        return 0;

    errno = EIO;  /* Hangup or error without the requested readiness. */
    return -1;
}

static void print_bytes(const char *label, const unsigned char *data, size_t len)
{
    printf("%s", label);
    for (size_t i = 0; i < len; ++i)
        printf(" %02X", (unsigned int)data[i]);
    putchar('\n');
    fflush(stdout);
}

int main(int argc, char **argv)
{
    const unsigned char tx[] = {0x55, 0x00, 0x0d, 0x0a, 0xaa};
    unsigned char rx[sizeof tx];
    struct termios original, config;
    int result = 1;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <tty-device>\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], "/dev/ttymxc0") == 0) {
        fprintf(stderr, "Do not use the board's login console for this test.\n");
        return 1;
    }

    int fd = open(argv[1], O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        perror("open");
        return 1;
    }
    if (tcgetattr(fd, &original) < 0) {
        perror("tcgetattr");
        goto done;
    }

    config = original;
    cfmakeraw(&config);
    config.c_iflag &= ~(IXON | IXOFF | IXANY);
    config.c_cflag &= ~(CSIZE | PARENB | CSTOPB | CRTSCTS);
    config.c_cflag |= CS8 | CLOCAL | CREAD;
    config.c_cc[VMIN] = 1;
    config.c_cc[VTIME] = 0;
    if (cfsetispeed(&config, B115200) < 0 || cfsetospeed(&config, B115200) < 0) {
        perror("cfset speed");
        goto done;
    }
    if (tcsetattr(fd, TCSANOW, &config) < 0) {
        perror("apply termios");
        goto restore;
    }
    if (tcflush(fd, TCIFLUSH) < 0) {
        perror("clear old input");
        goto restore;
    }

    size_t sent = 0;
    while (sent < sizeof tx) {
        ssize_t n = write(fd, tx + sent, sizeof tx - sent);
        if (n > 0) {
            sent += (size_t)n;
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else if (n == 0 || errno == EAGAIN || errno == EWOULDBLOCK) {
            if (wait_ready(fd, POLLOUT) == 0)
                continue;
            perror("waiting for TX");
            goto restore;
        } else {
            perror("write");
            goto restore;
        }
    }
    print_bytes("TX accepted by driver:", tx, sent);

    size_t received = 0;
    while (received < sizeof rx) {
        if (wait_ready(fd, POLLIN) < 0) {
            if (errno == ETIMEDOUT) {
                fprintf(stderr, "RX timeout: received %zu/%zu bytes\n",
                        received, sizeof rx);
                result = 2;
            } else {
                perror("waiting for RX");
            }
            goto restore;
        }

        ssize_t n = read(fd, rx + received, sizeof rx - received);
        if (n > 0) {
            received += (size_t)n;
            printf("read=%zd, progress=%zu/%zu\n", n, received, sizeof rx);
        } else if (n == 0) {
            fprintf(stderr, "serial input closed\n");
            goto restore;
        } else if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("read");
            goto restore;
        }
    }

    print_bytes("RX:", rx, received);
    if (memcmp(tx, rx, sizeof tx) == 0) {
        puts("PASS: all bytes match");
        result = 0;
    } else {
        fprintf(stderr, "FAIL: received bytes differ\n");
    }

restore:
    if (tcsetattr(fd, TCSANOW, &original) < 0) {
        perror("restore termios");
        result = 1;
    } else {
        puts("Restored original terminal settings.");
    }
done:
    close(fd);
    return result;
}
