ARM_CC := arm-linux-gnueabihf-gcc
CFLAGS := -std=c11 -Wall -Wextra
LDFLAGS := -static

TARGET := build/arm/key_poll

.PHONY: all clean
all: $(TARGET)

$(TARGET): src/key_poll.c
	mkdir -p $(@D)
	$(ARM_CC) $(CFLAGS) $(LDFLAGS) $< -o $@

clean:
	rm -f $(TARGET)
