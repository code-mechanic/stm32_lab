include docker/config_docker.mk

# Build the Docker image locally
.PHONY: docker_build
docker_build:
	@echo "Building Docker image $(DOCKER_PATH)..."
	@docker build -t $(DOCKER_PATH) ./docker

# Pull the Docker image from registry
.PHONY: docker_pull
docker_pull:
	@echo "Pulling Docker image $(DOCKER_PATH)..."
	@docker image pull $(DOCKER_PATH)

# Start the Docker container (with USB passthrough & available debug ports)
.PHONY: docker_start
docker_start:
	@docker inspect $(CONTAINER)$(QUIET) && { echo "Stopping existing container..."; docker stop $(CONTAINER)$(QUIET); docker rm $(CONTAINER)$(QUIET); } || true
	@echo "Starting container $(CONTAINER)..."
	@PORT_FLAGS=""; \
	for spec in "$(QEMU_PORT):1234" "$(OPENOCD_GDB_PORT):3333" "$(OPENOCD_TELNET_PORT):4444"; do \
		hp="$${spec%%:*}"; cp="$${spec##*:}"; \
		if ss -tln 2>/dev/null | grep -qE "[:.]$$hp[[:space:]]"; then \
			echo "Warning: host port $$hp is already allocated; skipping -p $$hp:$$cp" >&2; \
		else \
			PORT_FLAGS="$$PORT_FLAGS -p $$hp:$$cp"; \
		fi; \
	done; \
	docker run -it -d --name $(CONTAINER) \
		--restart=unless-stopped \
		--add-host=host.docker.internal:host-gateway \
		$$PORT_FLAGS \
		$$( [ -d /dev/bus/usb ] && echo "$(USB_FLAGS)" ) \
		-v $(CURDIR):$(ROOT_DIR) \
		-w $(ROOT_DIR) $(DOCKER_PATH)
	@echo "Container $(CONTAINER) is running."

# Ensure the container is running (internal helper)
.PHONY: _docker_ensure
_docker_ensure:
ifneq ($(DOCKER),)
	@docker inspect -f '{{.State.Running}}' $(CONTAINER) 2>/dev/null | grep -q true || $(MAKE) docker_start
endif

# Open interactive bash shell inside the container
.PHONY: docker_interact docker_shell
docker_interact docker_shell: _docker_ensure
	@docker exec -it --user $(LOCAL_UID):$(LOCAL_GID) --env HOME=/tmp $(CONTAINER) /bin/bash

# Stop the container
.PHONY: docker_stop
docker_stop:
	@echo "Stopping $(CONTAINER)..."
	@docker stop $(CONTAINER)$(QUIET) || true
	@docker rm $(CONTAINER)$(QUIET) || true

# Remove the docker image and container
.PHONY: docker_clean
docker_clean: docker_stop
	@docker image rm $(DOCKER_PATH)$(QUIET) || true

# Check docker image and container usage
.PHONY: docker_check_usage
docker_check_usage:
	@echo "\033[36mIMAGE LIST:\033[0m"
	@docker image ls $(DOCKER_IMG)
	@echo "\n\033[36mCONTAINER LIST:\033[0m"
	@docker container ls -a -f name=$(CONTAINER)
	@echo "\n\033[36mDISK USAGE:\033[0m"
	@docker system df

# Prune system
.PHONY: docker_prune
docker_prune:
	@docker system prune -a -f
