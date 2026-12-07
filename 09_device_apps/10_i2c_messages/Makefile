ARM_CC := arm-linux-gnueabihf-gcc
HOST_CC := gcc
CFLAGS := -std=c11 -Wall -Wextra

ARM_APP := build/arm/i2c_messages
HOST_APP := build/host/i2c_messages
SOURCE := src/i2c_messages.c

.PHONY: all host clean
all: $(ARM_APP)
host: $(HOST_APP)

$(ARM_APP): $(SOURCE)
	mkdir -p $(@D)
	$(ARM_CC) $(CFLAGS) -static $< -o $@

$(HOST_APP): $(SOURCE)
	mkdir -p $(@D)
	$(HOST_CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(ARM_APP) $(HOST_APP)
