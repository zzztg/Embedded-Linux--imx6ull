#define _POSIX_C_SOURCE 200809L

/* Capture configuration for the board's ICM20608 IIO device. */
#include "iio_capture.h"

#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef IIO_SYSFS
#define IIO_SYSFS "/sys/bus/iio/devices/iio:device1"
#endif
#define SCAN_DIR IIO_SYSFS "/scan_elements/"
#define BUFFER_ENABLE IIO_SYSFS "/buffer/enable"

static const char *const axes[] = {
    SCAN_DIR "in_accel_x_en", SCAN_DIR "in_accel_y_en", SCAN_DIR "in_accel_z_en"
};

static int expect_setting(const char *path, const char *expected)
{
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return -1;
    }

    char value[64];
    if (fgets(value, sizeof value, file) == NULL) {
        fprintf(stderr, "%s: could not read setting\n", path);
        fclose(file);
        return -1;
    }
    if (fclose(file) == EOF) {
        perror(path);
        return -1;
    }

    value[strcspn(value, "\r\n")] = '\0';
    if (strcmp(value, expected) != 0) {
        fprintf(stderr, "%s: expected '%s', got '%s'\n", path, expected, value);
        return -1;
    }
    return 0;
}

static int write_switch(const char *path, char state)
{
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        perror(path);
        return -1;
    }

    const char text[] = {state, '\n'};
    ssize_t size;
    do {
        size = write(fd, text, sizeof text);
    } while (size < 0 && errno == EINTR);

    int result = 0;
    if (size < 0) {
        perror(path);
        result = -1;
    } else if ((size_t)size != sizeof text) {
        fprintf(stderr, "%s: incomplete setting write\n", path);
        result = -1;
    }
    if (close(fd) < 0) {
        perror(path);
        result = -1;
    }
    return result;
}

static int check_scan_settings(void)
{
    glob_t switches = {0};
    if (glob(SCAN_DIR "*_en", GLOB_ERR, NULL, &switches) != 0) {
        fprintf(stderr, "%s: cannot list scan switches\n", SCAN_DIR);
        globfree(&switches);
        return -1;
    }
    int result = 0;
    for (size_t i = 0; i < switches.gl_pathc; ++i) {
        if (expect_setting(switches.gl_pathv[i], "0") < 0) {
            result = -1;
            break;
        }
    }
    globfree(&switches);
    if (result < 0)
        return -1;

    for (size_t i = 0; i < sizeof axes / sizeof axes[0]; ++i) {
        char path[sizeof SCAN_DIR + 32];
        char axis = "xyz"[i];
        const char index[] = {(char)('0' + i), '\0'};
        snprintf(path, sizeof path, SCAN_DIR "in_accel_%c_index", axis);
        if (expect_setting(path, index) < 0)
            return -1;
        snprintf(path, sizeof path, SCAN_DIR "in_accel_%c_type", axis);
        if (expect_setting(path, "be:s16/16>>0") < 0)
            return -1;
    }
    return 0;
}

int iio_capture_start(struct iio_capture *capture)
{
    if (expect_setting(IIO_SYSFS "/name", "icm20608") < 0 ||
        expect_setting(BUFFER_ENABLE, "0") < 0 ||
        expect_setting(IIO_SYSFS "/trigger/current_trigger", "icm20608-dev1") < 0 ||
        check_scan_settings() < 0)
        return -1;

    for (size_t i = 0; i < sizeof axes / sizeof axes[0]; ++i) {
        capture->axes_touched = i + 1;
        if (write_switch(axes[i], '1') < 0)
            return -1;
    }
    capture->buffer_touched = 1;
    if (write_switch(BUFFER_ENABLE, '1') < 0)
        return -1;

    puts("IIO capture enabled: X, Y, Z.");
    return 0;
}

int iio_capture_stop(const struct iio_capture *capture)
{
    if (capture->buffer_touched && write_switch(BUFFER_ENABLE, '0') < 0)
        return -1;

    int result = 0;
    for (size_t i = 0; i < capture->axes_touched; ++i) {
        if (write_switch(axes[i], '0') < 0)
            result = -1;
    }
    if (result == 0 && capture->axes_touched != 0)
        puts("Restored initial buffer and channel settings.");
    return result;
}
