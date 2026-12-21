MCU            ?= stm32g474re
TOOLCHAIN      ?= arm
APP            ?= hello_world
BUILD_TYPE     ?= Debug
TOOLCHAIN_PATH ?= /usr
GENERATOR      ?= Ninja

TOOLCHAIN_FILE := cmake/toolchain_$(MCU)_$(TOOLCHAIN).cmake
APP_NAME       := $(notdir $(APP))
BUILD_DIR      := build/$(MCU)/$(APP)/$(BUILD_TYPE)
ELF_FILE       := $(BUILD_DIR)/application/$(APP)/$(APP_NAME).elf
BIN_FILE       := $(BUILD_DIR)/application/$(APP)/$(APP_NAME).bin
HEX_FILE       := $(BUILD_DIR)/application/$(APP)/$(APP_NAME).hex

.PHONY: configure build rebuild clean distclean size

configure: _docker_ensure
	@echo "Configuring $(APP) for $(MCU) ($(BUILD_TYPE))..."
	@$(DOCKER) cmake -S . -B $(BUILD_DIR) -G $(GENERATOR) \
		-DCMAKE_TOOLCHAIN_FILE=$(TOOLCHAIN_FILE) \
		-DTOOLCHAIN_PATH=$(TOOLCHAIN_PATH) \
		-DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
		-DMCU=$(MCU) \
		-DAPP=$(APP)

build: configure
	@echo "Building $(APP) ($(BUILD_TYPE))..."
	@$(DOCKER) cmake --build $(BUILD_DIR) --parallel

rebuild: clean build

size: build
	@$(DOCKER) arm-none-eabi-size --format=berkeley $(ELF_FILE)

clean:
	@rm -rf $(BUILD_DIR)

distclean:
	@rm -rf build
