DOCKER_IMG          := ghcr.io/code-mechanic/stm32_lab
DOCKER_VERSION      := latest
DOCKER_PATH         := $(DOCKER_IMG):$(DOCKER_VERSION)
CONTAINER           := stm32_lab_builder
ROOT_DIR            := /home/stm32_lab
QUIET               := >/dev/null 2>&1
LOCAL_UID           ?= $(shell id -u)
LOCAL_GID           ?= $(shell id -g)

# USB device passthrough (Linux only, optional)
USB_FLAGS           := --privileged -v /dev/bus/usb:/dev/bus/usb

# GDB / OpenOCD ports for host debugging (override if another container already uses defaults)
QEMU_PORT           ?= 1234
OPENOCD_GDB_PORT    ?= 3333
OPENOCD_TELNET_PORT ?= 4444

# Run commands in the local docker container when on the host with Docker installed.
# Inside the container (/.dockerenv exists) or when Docker is absent, run directly.
ifeq (, $(wildcard /.dockerenv))
  ifneq (, $(shell which docker 2>/dev/null))
    DOCKER := docker exec --user $(LOCAL_UID):$(LOCAL_GID) --env HOME=/tmp $(CONTAINER)
  else
    DOCKER :=
  endif
else
  DOCKER :=
endif
