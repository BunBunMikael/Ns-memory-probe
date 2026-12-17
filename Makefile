.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error DEVKITPRO is not set. Install devkitPro and libnx.)
endif

include $(DEVKITPRO)/libnx/switch_rules

TARGET := memory_probe
BUILD := build
SOURCES := source
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS := -g -Wall -O2 -ffunction-sections $(ARCH) -D__SWITCH__
CFLAGS += $(shell $(DEVKITPRO)/bin/aarch64-none-elf-pkg-config --cflags libnx 2>/dev/null)
LDFLAGS := -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $@).map
LIBS := -lnx

.PHONY: all clean
all: $(TARGET).nro

$(BUILD):
	@mkdir -p $@

$(TARGET).elf: $(wildcard $(SOURCES)/*.c) | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS)

$(TARGET).nacp:
	$(NACPTOOL) --create "Switch Memory Probe" "OpenAI" "1.0.0" $@

$(TARGET).nro: $(TARGET).elf $(TARGET).nacp
	$(ELF2NRO) $< $@ --nacp=$(CURDIR)/$(TARGET).nacp

clean:
	@rm -rf $(BUILD) $(TARGET).elf $(TARGET).nro $(TARGET).nacp
