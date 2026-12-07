# MotionSense — Luckfox SDK app integration.
#
# project/app/Makefile discovers this via $(wildcard ./*/Makefile), so no
# vendor file has to be edited to add this app to the SDK build.
#
# Makefile.param supplies the cross toolchain, the media library paths and
# RK_APP_OUTPUT, whose bin/ lib/ share/ subdirs build.sh then copies into the
# oem partition (see __PACKAGE_OEM in project/build.sh).
#
# This wrapper only drives the existing CMake build; the standalone
# `cmake -S . -B build` flow keeps working unchanged.

# Evaluate before the include: Makefile.param pulls in .BoardConfig.mk, which
# would otherwise be what $(lastword $(MAKEFILE_LIST)) points at.
CURRENT_DIR := $(shell dirname $(realpath $(lastword $(MAKEFILE_LIST))))

# Makefile.param's copy/strip macros use bash syntax ([[ ]]), and GNU make does
# not pass SHELL down to sub-makes, so it has to be set here too.
SHELL := /bin/bash

include ../Makefile.param
MS_BUILD_DIR := $(CURRENT_DIR)/build-sdk
MS_STAGE_DIR := $(CURRENT_DIR)/install-sdk
# What is installed on the board as it is: scripts and their configuration.
MS_ONBOARD_DIR := $(CURRENT_DIR)/onboard

# Go agent. GOARM=7 for the Cortex-A7, and no CGO: modernc.org/sqlite is a
# pure-Go implementation, so nothing has to link against uclibc.
# -s -w -trimpath takes the binary from 15.7MB to 11MB; note this is also why
# the agent must not go through MAROC_STRIP_DEBUG_SYMBOL below, which runs
# GNU strip and is not something to point at a Go binary.
#
# -buildvcs=false because Go otherwise stamps the commit into the binary by
# running git, which fails outright wherever the build user does not own the
# checkout -- a plain `docker run -v $PWD:...` as root, or CI. The failure
# lands at the very end of a 20 minute build and leaves a partial image.
MS_AGENT_DIR := $(CURRENT_DIR)/agent
MS_AGENT_BIN := motionsense-agent
MS_GO_ENV := GOOS=linux GOARCH=arm GOARM=7 CGO_ENABLED=0
# Baseboard self-test; S98bringup runs it when STOP is held at power-on.
MS_BRINGUP_DIR := $(CURRENT_DIR)/hardware/promax-baseboard/bringup

# Where the SDK's freshly built Rockchip media libraries and headers live.
MS_MEDIA_DIR := $(RK_APP_PATH_LIB_INCLUDE)

# Built only for a board config that names it, as the vendor's apps are.
ifneq (, $(filter MOTIONSENSE, $(RK_APP_TYPE)))
all: c-daemon go-agent
else
all:
	@echo "build MotionSense skipped: RK_APP_TYPE has no MOTIONSENSE"
endif

# Explicit ordering: Makefile.param sets MAKEFLAGS += -j, so without this the
# two would race and the strip below could catch a half-written agent binary.
go-agent: c-daemon

c-daemon:
	@echo -e "$(C_GREEN) [MotionSense] configure $(C_NORMAL)"
	cmake -S $(CURRENT_DIR) -B $(MS_BUILD_DIR) \
		-DCMAKE_C_COMPILER=$(RK_APP_CROSS)-gcc \
		-DCMAKE_CXX_COMPILER=$(RK_APP_CROSS)-g++ \
		-DCMAKE_INSTALL_PREFIX=$(MS_STAGE_DIR) \
		-DMS_RK_MEDIA_DIR=$(MS_MEDIA_DIR)
	@echo -e "$(C_GREEN) [MotionSense] build $(C_NORMAL)"
	cmake --build $(MS_BUILD_DIR) -j$(RK_APP_JOBS)
	cmake --install $(MS_BUILD_DIR)
	# MAROC_COPY_PKG_TO_APP_OUTPUT only copies, so a file dropped from the
	# install set would linger here and still be packaged. Clear our own
	# subdirectory first; the shared bin/ and lib/ are not ours to wipe.
	rm -rf $(RK_APP_OUTPUT)/share/MotionSense
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_STAGE_DIR)/MotionSense)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_STAGE_DIR)/ms-vendor)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/update/ms-update)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/RkLunch.sh)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/bin, $(MS_ONBOARD_DIR)/ms-hwaddr)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/share/MotionSense/fonts, $(MS_STAGE_DIR)/fonts)
	# root/ goes into the rootfs, not the oem partition (__PACKAGE_ROOTFS).
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/init.d, $(MS_ONBOARD_DIR)/S99motionsense)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/init.d, $(MS_ONBOARD_DIR)/S98bringup)
	# Scripts of ours that are gone, which an output directory from before may still hold.
	rm -f $(RK_APP_OUTPUT)/root/etc/init.d/S51usbaddr $(RK_APP_OUTPUT)/root/etc/init.d/S49sshdir
	# Takes the place of the vendor's script of this name.
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/init.d, $(MS_ONBOARD_DIR)/S50usbdevice)
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/etc/ssh, $(MS_ONBOARD_DIR)/sshd_config)
	# In the rootfs, not oem: the network must come up even if oem does not.
	$(call MAROC_COPY_PKG_TO_APP_OUTPUT, $(RK_APP_OUTPUT)/root/usr/bin, $(MS_ONBOARD_DIR)/ms-net)
	$(call MAROC_STRIP_DEBUG_SYMBOL, $(RK_APP_OUTPUT)/bin)

go-agent:
	@command -v go >/dev/null || { \
		echo -e "$(C_RED) [MotionSense] go not found; it builds the agent daemon.$(C_NORMAL)"; \
		echo "   Use the SDK devcontainer, or install Go and re-run."; \
		exit 1; }
	@echo -e "$(C_GREEN) [MotionSense] build web pages $(C_NORMAL)"
	$(CURRENT_DIR)/scripts/build-web.sh
	@echo -e "$(C_GREEN) [MotionSense] build agent ($(shell go version 2>/dev/null | cut -d" " -f3)) $(C_NORMAL)"
	cd $(MS_AGENT_DIR) && $(MS_GO_ENV) \
		go build -trimpath -buildvcs=false \
			-ldflags="-s -w -X github.com/motionsense/agent/internal/server.Version=$$($(CURRENT_DIR)/scripts/version.sh)" \
			-o $(RK_APP_OUTPUT)/bin/$(MS_AGENT_BIN) .
	@echo -e "$(C_GREEN) [MotionSense] build baseboard self-test $(C_NORMAL)"
	cd $(MS_BRINGUP_DIR) && $(MS_GO_ENV) \
		go build -trimpath -buildvcs=false -ldflags="-s -w" -o $(RK_APP_OUTPUT)/bin/bringup .

clean:
	rm -rf $(MS_BUILD_DIR) $(MS_STAGE_DIR) $(MS_AGENT_DIR)/static/v2
	rm -f $(RK_APP_OUTPUT)/bin/$(MS_AGENT_BIN) $(RK_APP_OUTPUT)/bin/bringup

distclean: clean

info:
	@echo "MotionSense: cross=$(RK_APP_CROSS) media=$(MS_MEDIA_DIR) out=$(RK_APP_OUTPUT)"
	@echo "      agent: $(MS_GO_ENV) -> $(MS_AGENT_BIN)"

.PHONY: all c-daemon go-agent clean distclean info
