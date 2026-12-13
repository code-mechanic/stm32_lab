DOCKER_IMG          := ghcr.io/code-mechanic/stm32_lab
DOCKER_VERSION      := latest
DOCKER_PATH         := $(DOCKER_IMG):$(DOCKER_VERSION)
CONTAINER           := stm32_lab_builder
ROOT_DIR            := /home/stm32_lab
QUIET               := >/dev/null 2>&1
LOCAL_UID           ?= $(shell id -u)
LOCAL_GID           ?= $(shell id -g)

# Run build commands in the local Docker container when on the host with Docker installed.
# Inside the container (/.dockerenv exists) or when Docker is absent, run directly.
# Host flashing, reset, GDB server, and serial targets run natively on the host (see make/flash.mk).
ifeq (, $(wildcard /.dockerenv))
  ifneq (, $(shell which docker 2>/dev/null))
    DOCKER := docker exec --user $(LOCAL_UID):$(LOCAL_GID) --env HOME=/tmp $(CONTAINER)
  else
    DOCKER :=
  endif
else
  DOCKER :=
endif
