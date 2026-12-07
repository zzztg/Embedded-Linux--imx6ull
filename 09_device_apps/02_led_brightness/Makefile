ARM_CC := arm-linux-gnueabihf-gcc
CFLAGS := -std=c11 -Wall -Wextra
LDFLAGS := -static

TARGET := build/arm/led_brightness

.PHONY: all clean
all: $(TARGET)

$(TARGET): src/led_brightness.c
	mkdir -p $(@D)
	$(ARM_CC) $(CFLAGS) $(LDFLAGS) $< -o $@

clean:
	rm -f $(TARGET)
