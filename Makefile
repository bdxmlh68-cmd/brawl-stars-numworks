Q ?= @
CC = arm-none-eabi-gcc
BUILD_DIR = target
NWLINK = npx --yes --package=nwlink@1.0.0 nwlink

.PHONY: all build clean
all: build
build: $(BUILD_DIR)/diep-io.nwa

CFLAGS = -std=c11 -Os -Wall -Wextra -Iinclude
CFLAGS += $(shell $(NWLINK) eadk-cflags-device)
CFLAGS += -ffunction-sections -fdata-sections -flto -fwhole-program -fvisibility=internal
LDFLAGS = -Wl,--relocatable -nostartfiles --specs=nano.specs
LDFLAGS += -Wl,-e,main -Wl,-u,eadk_app_name -Wl,-u,eadk_app_icon -Wl,-u,eadk_api_level
LDFLAGS += -Wl,--gc-sections -flinker-output=nolto-rel

$(BUILD_DIR)/diep-io.nwa: $(BUILD_DIR)/main.o $(BUILD_DIR)/icon.o
	@echo "LINK    $@"
	$(Q) $(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/main.o: src/main.c | $(BUILD_DIR)
	@echo "CC      $<"
	$(Q) $(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon.o: src/icon.png | $(BUILD_DIR)
	@echo "ICON    $<"
	$(Q) $(NWLINK) png-icon-o $< $@

$(BUILD_DIR):
	$(Q) mkdir -p $@

clean:
	$(Q) rm -rf $(BUILD_DIR)
