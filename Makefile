# Stubn DS developer commands. Run `make help` for an overview.
#
# Host builds use your system compiler and CMake. DS builds use either a
# native BlocksDS install ($BLOCKSDS set, e.g. via `source /opt/wonderful/bin/wf-env`)
# or the pinned Docker image (`make ds-docker`).

DOCKER_IMAGE ?= stubn-ds-toolchain:blocksds-1.25.0
JOBS ?= $(shell getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)
PREVIEW_DIR ?= build/preview
ROM := build/ds/apps/kortnen/kortnen.nds

.PHONY: icons pico help test host preview ds ds-docker docker-image dist format clean

help:
	@echo "make icons       Regenerate the ROM and Pico icons"
	@echo "make pico        Package Alpenglow and icon overrides (Pillow >= 10.1)"
	@echo "make test        Build and run native unit tests (sanitizers on)"
	@echo "make preview     Render every app's screens to PNG in $(PREVIEW_DIR)"
	@echo "make ds          Build the .nds ROM with a local BlocksDS install"
	@echo "make ds-docker   Build the .nds ROM inside the pinned Docker image"
	@echo "make dist        Copy built ROMs into dist/"
	@echo "make format      Format C++ sources with clang-format"
	@echo "make clean       Remove build outputs"

icons:
	@set -e; for app in kortnen raafn code home studio; do \
		for ext in png bmp; do \
			python3 tools/icons/make_icon.py assets/icons/$$app-icon.txt apps/$$app/icon.$$ext; \
		done; \
	done

pico: icons
	python3 tools/pico/alpenglow.py

host:
	cmake --preset host
	cmake --build --preset host -j $(JOBS)

test: host
	ctest --preset host

preview: host
	@mkdir -p $(PREVIEW_DIR)
	./build/host/apps/kortnen/kortnen-preview $(PREVIEW_DIR) 2
	python3 tools/cards/build_deck.py assets/cards/tyrol --animations $(PREVIEW_DIR)/anim
	./build/host/apps/raafn/raafn-preview $(PREVIEW_DIR) 2
	python3 tools/fighters/build_fighters.py assets/fighters --preview $(PREVIEW_DIR)/fighters
	./build/host/apps/code/code-preview $(PREVIEW_DIR) 2
	./build/host/apps/home/home-preview $(PREVIEW_DIR) 2
	./build/host/apps/studio/studio-preview $(PREVIEW_DIR) 2

ds:
	@if [ -z "$$BLOCKSDS" ]; then \
		echo "BLOCKSDS is not set. Run 'source /opt/wonderful/bin/wf-env' or use 'make ds-docker'."; \
		exit 1; \
	fi
	cmake --preset ds
	cmake --build --preset ds -j $(JOBS)
	@echo "ROMs: $(ROM) build/ds/apps/raafn/raafn.nds build/ds/apps/code/code.nds build/ds/apps/studio/studio.nds"

docker-image:
	docker build -t $(DOCKER_IMAGE) tools/docker

ds-docker: docker-image
	docker run --rm --user "$$(id -u):$$(id -g)" -v "$(CURDIR)":/work -w /work $(DOCKER_IMAGE) \
		bash -c 'cmake --preset ds-docker && cmake --build --preset ds-docker -j $(JOBS)'
	@echo "ROM: build/ds-docker/apps/kortnen/kortnen.nds"

dist:
	@mkdir -p dist
	@for rom in build/ds/apps/*/*.nds build/ds-docker/apps/*/*.nds; do \
		if [ -f "$$rom" ]; then cp -v "$$rom" dist/; fi; \
	done

format:
	find apps packages tests -name '*.cpp' -o -name '*.hpp' | xargs clang-format -i

clean:
	rm -rf build dist
