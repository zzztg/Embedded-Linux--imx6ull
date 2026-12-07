#include <errno.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <stdio.h>
#include <string.h>

enum scenario { FULL, SHORT, NO_ACK };

/* Software model of a read-only device at 0x50, register 0x0010. */
static int simulate_transfer(const struct i2c_rdwr_ioctl_data *request,
                             enum scenario scenario)
{
    const unsigned char reg[] = {0x00, 0x10};
    const unsigned char value[] = {0x11, 0x22, 0x33, 0x44};
    const struct i2c_msg *msg = request->msgs;

    if (request->nmsgs != 2 ||
        msg[0].addr != 0x50 || msg[0].flags != 0 ||
        msg[0].len != sizeof reg || memcmp(msg[0].buf, reg, sizeof reg) != 0 ||
        msg[1].addr != 0x50 || msg[1].flags != I2C_M_RD ||
        msg[1].len != sizeof value) {
        errno = EINVAL;
        return -1;
    }

    if (scenario == NO_ACK) {
        errno = ENXIO;
        return -1;
    }
    if (scenario == SHORT)
        return 1;

    memcpy(msg[1].buf, value, sizeof value);
    return 2;
}

int main(int argc, char **argv)
{
    enum scenario scenario;
    if (argc == 2 && strcmp(argv[1], "ok") == 0) {
        scenario = FULL;
    } else if (argc == 2 && strcmp(argv[1], "short") == 0) {
        scenario = SHORT;
    } else if (argc == 2 && strcmp(argv[1], "no-ack") == 0) {
        scenario = NO_ACK;
    } else {
        fprintf(stderr, "Usage: %s ok|short|no-ack\n", argv[0]);
        return 2;
    }

    unsigned char reg[] = {0x00, 0x10};
    unsigned char data[4] = {0};
    struct i2c_msg msgs[] = {
        { .addr = 0x50, .flags = 0,        .len = sizeof reg,  .buf = reg  },
        { .addr = 0x50, .flags = I2C_M_RD, .len = sizeof data, .buf = data },
    };
    struct i2c_rdwr_ioctl_data request = { .msgs = msgs, .nmsgs = 2 };

    puts("SIMULATION: no physical I2C transfer");
    printf("msg[0]: addr=0x%02X write %u bytes: %02X %02X\n",
           (unsigned int)msgs[0].addr, (unsigned int)msgs[0].len,
           (unsigned int)reg[0], (unsigned int)reg[1]);
    printf("msg[1]: addr=0x%02X read %u bytes\n",
           (unsigned int)msgs[1].addr, (unsigned int)msgs[1].len);
    fflush(stdout);

    int rc = simulate_transfer(&request, scenario);
    if (rc < 0) {
        perror("simulated transfer");
        return 1;
    }
    printf("completed %d/%u messages\n", rc, (unsigned int)request.nmsgs);
    if (rc != (int)request.nmsgs)
        return 1;

    printf("data: %02X %02X %02X %02X\n", (unsigned int)data[0],
           (unsigned int)data[1], (unsigned int)data[2], (unsigned int)data[3]);
    return 0;
}
