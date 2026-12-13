OPENOCD_IF          ?= interface/stlink.cfg
OPENOCD_TARGET      ?= target/stm32g4x.cfg
OPENOCD_GDB_PORT    ?= 3333
OPENOCD_TELNET_PORT ?= 4444
SERIAL_PORT         ?= /dev/ttyACM0
BAUDRATE            ?= 115200

.PHONY: flash stflash erase reset gdb_server serial

# Hardware flashing, reset, GDB server, and serial targets execute directly on the host machine.
flash: build
	@echo "Flashing $(ELF_FILE) via host OpenOCD..."
	@openocd -f $(OPENOCD_IF) -f $(OPENOCD_TARGET) \
		-c "program $(ELF_FILE) verify reset exit"

stflash: build
	@echo "Flashing $(BIN_FILE) via host st-flash..."
	@st-flash --reset write $(BIN_FILE) 0x08000000

erase:
	@st-flash erase

reset:
	@st-flash reset

gdb_server:
	@echo "Starting host OpenOCD GDB server on port $(OPENOCD_GDB_PORT) (telnet $(OPENOCD_TELNET_PORT))..."
	@openocd -f $(OPENOCD_IF) -f $(OPENOCD_TARGET) \
		-c "gdb_port $(OPENOCD_GDB_PORT)" \
		-c "telnet_port $(OPENOCD_TELNET_PORT)"

serial:
	@picocom -b $(BAUDRATE) $(SERIAL_PORT)
