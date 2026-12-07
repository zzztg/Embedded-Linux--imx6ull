#define _DEFAULT_SOURCE

#include <fcntl.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>

static void print_baud(const char *label, speed_t speed)
{
    static const struct {
        speed_t setting;
        unsigned int baud;
    } rates[] = {
        { B0, 0 }, { B1200, 1200 }, { B2400, 2400 }, { B4800, 4800 },
        { B9600, 9600 }, { B19200, 19200 }, { B38400, 38400 },
        { B57600, 57600 }, { B115200, 115200 }, { B230400, 230400 },
    };

    for (size_t i = 0; i < sizeof(rates) / sizeof(rates[0]); ++i) {
        if (speed == rates[i].setting) {
            printf("%s=%u\n", label, rates[i].baud);
            return;
        }
    }
    printf("%s=unmapped (termios code %lu)\n", label, (unsigned long)speed);
}

static unsigned int data_bits(tcflag_t flags)
{
    switch (flags & CSIZE) {
    case CS5: return 5;
    case CS6: return 6;
    case CS7: return 7;
    case CS8: return 8;
    default: return 0;
    }
}

static const char *parity_name(tcflag_t flags)
{
    if (!(flags & PARENB)) {
        return "none";
    }
    if (flags & CMSPAR) {
        return (flags & PARODD) ? "mark" : "space";
    }
    return (flags & PARODD) ? "odd" : "even";
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <tty-device-path>\n", argv[0]);
        return 2;
    }

    int fd = open(argv[1], O_RDONLY | O_NOCTTY | O_NONBLOCK);
    if (fd == -1) {
        perror(argv[1]);
        return 1;
    }

    struct termios settings;
    if (tcgetattr(fd, &settings) == -1) {
        perror("tcgetattr");
        close(fd);
        return 1;
    }

    printf("device=%s\n", argv[1]);
    print_baud("input_baud", cfgetispeed(&settings));
    print_baud("output_baud", cfgetospeed(&settings));
    printf("data_bits=%u\n", data_bits(settings.c_cflag));
    printf("parity=%s\n", parity_name(settings.c_cflag));
    printf("stop_bits=%d\n", (settings.c_cflag & CSTOPB) ? 2 : 1);
    printf("rts_cts=%s\n", (settings.c_cflag & CRTSCTS) ? "on" : "off");

    if (close(fd) == -1) {
        perror("close serial device");
        return 1;
    }
    return 0;
}
