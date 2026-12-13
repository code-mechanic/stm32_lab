.DEFAULT_GOAL := help

include docker/targets_docker.mk
include make/build.mk
include make/flash.mk

.PHONY: help
help:
	@echo "STM32 Lab Build & Workflow Targets"
	@echo ""
	@echo "Variables (with defaults):"
	@echo "  MCU=$(MCU)  APP=$(APP)  BUILD_TYPE=$(BUILD_TYPE)  TOOLCHAIN=$(TOOLCHAIN)"
	@echo ""
	@echo "Docker (build only):"
	@echo "  make docker_build       Build the Docker image"
	@echo "  make docker_start       Start the build container"
	@echo "  make docker_shell       Open an interactive shell inside the container"
	@echo "  make docker_stop        Stop and remove the container"
	@echo ""
	@echo "Build (runs in Docker):"
	@echo "  make configure          Run CMake configure"
	@echo "  make build              Configure and build $(APP) for $(MCU)"
	@echo "  make rebuild            Clean and build"
	@echo "  make size               Print ELF memory usage"
	@echo "  make clean              Remove current target build directory"
	@echo "  make distclean          Remove entire build/ directory"
	@echo ""
	@echo "Hardware Flash & Serial (runs on host):"
	@echo "  make flash              Program ELF via OpenOCD"
	@echo "  make stflash            Program BIN via st-flash"
	@echo "  make erase              Erase flash via st-flash"
	@echo "  make reset              Reset MCU via st-flash"
	@echo "  make gdb_server         Start OpenOCD GDB server (port $(OPENOCD_GDB_PORT))"
	@echo "  make serial             Open serial console (picocom $(SERIAL_PORT) @ $(BAUDRATE))"
