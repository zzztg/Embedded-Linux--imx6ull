ARM_CC := arm-linux-gnueabihf-gcc
CPPFLAGS := -I../15_iio_decode/src
CFLAGS := -std=c11 -Wall -Wextra
LDFLAGS := -static

TARGET := build/arm/iio_stream

.PHONY: all clean
all: $(TARGET)

$(TARGET): src/iio_stream.c ../15_iio_decode/src/iio_xyz.h
	mkdir -p $(@D)
	$(ARM_CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $< -o $@

clean:
	rm -f $(TARGET)
