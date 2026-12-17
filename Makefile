.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error DEVKITPRO is not set. Install devkitPro.)
endif

TARGET := memory_probe
SOURCES := source

APP_TITLE := Switch Memory Probe
APP_AUTHOR := Ns-memory-probe
APP_VERSION := 1.0.0

ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS := -g -Wall -O2 -ffunction-sections $(ARCH) -D__SWITCH__
CFLAGS += -I$(DEVKITPRO)/libnx/include
LDFLAGS := -specs=$(DEVKITPRO)/libnx/switch.specs $(ARCH) -Wl,--gc-sections
LIBS := -L$(DEVKITPRO)/libnx/lib -lnx

include $(DEVKITPRO)/libnx/switch_rules

.PHONY: all clean
all: $(TARGET).nro

$(TARGET).elf: $(SOURCES)/main.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LIBS)

$(TARGET).nro: $(TARGET).elf $(TARGET).nacp
	elf2nro $< $@ --nacp=$(TARGET).nacp

clean:
	rm -f $(TARGET).elf $(TARGET).nro $(TARGET).nacp $(TARGET).elf.map
