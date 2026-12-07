ARM_CC := arm-linux-gnueabihf-gcc
CFLAGS := -std=c11 -Wall -Wextra
LDFLAGS := -static

TARGET := build/arm/key_led

.PHONY: all clean
all: $(TARGET)

$(TARGET): src/key_led.c
	mkdir -p $(@D)
	$(ARM_CC) $(CFLAGS) $(LDFLAGS) $< -o $@

clean:
	rm -f $(TARGET)
