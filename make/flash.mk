OPENOCD_IF     ?= interface/stlink.cfg
OPENOCD_TARGET ?= target/stm32g4x.cfg
SERIAL_PORT    ?= /dev/ttyACM0
BAUDRATE       ?= 115200

.PHONY: flash stflash erase reset gdb_server serial

flash: build
	@echo "Flashing $(ELF_FILE) via OpenOCD..."
	@$(DOCKER) openocd -f $(OPENOCD_IF) -f $(OPENOCD_TARGET) \
		-c "program $(ELF_FILE) verify reset exit"

stflash: build
	@echo "Flashing $(BIN_FILE) via st-flash..."
	@$(DOCKER) st-flash --reset write $(BIN_FILE) 0x08000000

erase: _docker_ensure
	@$(DOCKER) st-flash erase

reset: _docker_ensure
	@$(DOCKER) st-flash reset

gdb_server: _docker_ensure
	@echo "Starting OpenOCD GDB server on port $(OPENOCD_GDB_PORT) (telnet $(OPENOCD_TELNET_PORT))..."
	@$(DOCKER) openocd -f $(OPENOCD_IF) -f $(OPENOCD_TARGET) \
		-c "bindto 0.0.0.0" \
		-c "gdb_port 3333" \
		-c "telnet_port 4444"

serial: _docker_ensure
	@$(DOCKER) picocom -b $(BAUDRATE) $(SERIAL_PORT)
