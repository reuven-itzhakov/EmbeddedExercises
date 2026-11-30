CC := $(HOME)/reuvenTemp/rpi-buildroot-2026.08/output/host/bin/aarch64-linux-gcc
STAGING := $(HOME)/reuvenTemp/rpi-buildroot-2026.08/output/staging
CFLAGS := -Wall -O2 -I$(STAGING)/usr/include
LDFLAGS := -L$(STAGING)/usr/lib -lgpiod

exLed/led: exLed/led.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)