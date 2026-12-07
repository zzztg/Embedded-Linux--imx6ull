#ifndef IIO_CAPTURE_H
#define IIO_CAPTURE_H

#include <stddef.h>

#ifndef IIO_NODE
#define IIO_NODE "/dev/iio:device1"
#endif

struct iio_capture {
    /* The initial state is checked to be disabled before these writes. */
    size_t axes_touched;
    int buffer_touched;
};

int iio_capture_start(struct iio_capture *capture);
int iio_capture_stop(const struct iio_capture *capture);

#endif
