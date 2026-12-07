ARM_CC := arm-linux-gnueabihf-gcc
CFLAGS := -std=c11 -Wall -Wextra
LDFLAGS := -static
LDLIBS := -lm

TARGET := build/arm/accel_read

.PHONY: all clean
all: $(TARGET)

$(TARGET): src/accel_read.c
	mkdir -p $(@D)
	$(ARM_CC) $(CFLAGS) $(LDFLAGS) $< -o $@ $(LDLIBS)

clean:
	rm -f $(TARGET)
