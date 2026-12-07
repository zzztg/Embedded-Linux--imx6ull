#define _DEFAULT_SOURCE

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

static void print_baud(const char *field, speed_t speed)
{
    if (speed == B9600) {
        printf(" %s=9600", field);
    } else if (speed == B115200) {
        printf(" %s=115200", field);
    } else {
        printf(" %s=termios-code-%lu", field, (unsigned long)speed);
    }
}

static void print_settings(const char *stage, const struct termios *settings)
{
    printf("%s:", stage);
    print_baud("input_baud", cfgetispeed(settings));
    print_baud("output_baud", cfgetospeed(settings));
    printf(" canonical=%s echo=%s\n",
           (settings->c_lflag & ICANON) ? "on" : "off",
           (settings->c_lflag & ECHO) ? "on" : "off");
}

static int settings_match(const struct termios *a, const struct termios *b)
{
    return a->c_iflag == b->c_iflag && a->c_oflag == b->c_oflag &&
           a->c_cflag == b->c_cflag && a->c_lflag == b->c_lflag &&
           cfgetispeed(a) == cfgetispeed(b) &&
           cfgetospeed(a) == cfgetospeed(b) &&
           memcmp(a->c_cc, b->c_cc, sizeof(a->c_cc)) == 0;
}

static int run_experiment(int fd)
{
    struct termios original;
    if (tcgetattr(fd, &original) == -1) {
        perror("tcgetattr before");
        return 1;
    }
    print_settings("before", &original);

    struct termios requested = original;
    cfmakeraw(&requested);
    requested.c_cflag &= ~(CSIZE | PARENB | PARODD | CMSPAR | CSTOPB | CRTSCTS);
    requested.c_cflag |= CS8 | CREAD | CLOCAL;
    requested.c_iflag &= ~(IXON | IXOFF | IXANY);
    requested.c_cc[VMIN] = 1;
    requested.c_cc[VTIME] = 0;
    if (cfsetispeed(&requested, B115200) == -1 ||
        cfsetospeed(&requested, B115200) == -1) {
        perror("set speed in termios");
        return 1;
    }

    int result = 0;
    struct termios actual;
    if (tcsetattr(fd, TCSANOW, &requested) == -1) {
        perror("tcsetattr apply");
        result = 1;
    } else if (tcgetattr(fd, &actual) == -1) {
        perror("tcgetattr applied");
        result = 1;
    } else {
        print_settings("applied", &actual);
        if (settings_match(&actual, &requested)) {
            puts("Applied settings verified: 115200 8N1, raw mode, flow control off.");
        } else {
            fprintf(stderr, "Applied settings differ from the requested settings.\n");
            result = 1;
        }
    }

    if (tcsetattr(fd, TCSANOW, &original) == -1) {
        perror("tcsetattr restore");
        return 1;
    }
    if (tcgetattr(fd, &actual) == -1) {
        perror("tcgetattr restored");
        return 1;
    }
    print_settings("restored", &actual);
    if (!settings_match(&actual, &original)) {
        fprintf(stderr, "Restored settings differ from the original settings.\n");
        return 1;
    }
    puts("Original settings verified.");
    return result;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <spare-tty-device>\n", argv[0]);
        return 2;
    }

    int fd = open(argv[1], O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd == -1) {
        perror(argv[1]);
        return 1;
    }

    int result = run_experiment(fd);
    if (close(fd) == -1) {
        perror("close serial device");
        return 1;
    }
    return result;
}
