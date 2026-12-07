ARM_CC := arm-linux-gnueabihf-gcc
CFLAGS := -std=c11 -Wall -Wextra
LDFLAGS := -static

TARGET := build/arm/uart_loopback

.PHONY: all clean
all: $(TARGET)

$(TARGET): src/uart_loopback.c
	mkdir -p $(@D)
	$(ARM_CC) $(CFLAGS) $(LDFLAGS) $< -o $@

clean:
	rm -f $(TARGET)
