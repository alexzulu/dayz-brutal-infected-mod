#!/usr/bin/make

.DEFAULT_GOAL := all
all: dist

DAYZ_SRV_DIR := $(shell find "$(HOME)/.local" "$(HOME)/.steam" -maxdepth 10 -type f -name DayZServer \
		-execdir test -f steam_appid.txt \; -execdir test -f dayzsetting.xml \; \
		-printf '%h\n' 2>/dev/null | head -1)
DAYZ_PROFILE := test-brutal-infected

## Check that the DayZServer dir exists
require-dayz-server:
	@test -n "$(DAYZ_SRV_DIR)" || { echo "DayZServer (DAYZ_SRV_DIR) dir not found" >&2; exit 1; }

## Install depbo tools into ./tools/depbo (used to build the mod)
tools/depbo:
	@mkdir -p ./tools
	curl -L -o ./tools/depbo.tgz \
		"https://mikero.bytex.digital/api/download?filename=depbo-tools-0.10.18-linux-amd64.tgz"
	tar xzfv ./tools/depbo.tgz -C ./tools
	mv -v ./tools/depbo-* ./tools/depbo
	rm -v ./tools/depbo.tgz

## Build the server-ready mod into ./dist
.PHONY: dist
dist: tools/depbo
	@rm -rf ./.build ./dist
	mkdir -pv ./.build ./dist/@brutal-infected/addons
	cp -rv ./config.cpp ./src ./.build/
	LD_LIBRARY_PATH=./tools/depbo/lib ./tools/depbo/bin/makepbo \
		-P -D -@=brutal-infected ./.build ./dist/@brutal-infected/addons/brutal-infected.pbo
	@rm -rf ./.build

## Remove the mod with its config (and other stuff) from the DayZ server dir
clean: require-dayz-server
	rm -rfv "$(DAYZ_SRV_DIR)/@brutal-infected" "$(DAYZ_SRV_DIR)/$(DAYZ_PROFILE)/brutal-infected"
	-rm -v "$(DAYZ_SRV_DIR)/$(DAYZ_PROFILE)/"*.log

## Build and deploy the mod into the server dir
deploy: require-dayz-server dist
	cp -rv ./dist/@brutal-infected "$(DAYZ_SRV_DIR)/"

## Build mod, deploy it, and run the server (press "Ctrl-C" or use "make stop" to stop)
start: require-dayz-server deploy
	cd "$(DAYZ_SRV_DIR)" && ./DayZServer -config=serverDZ.cfg -port=2302 \
		-profiles=$(DAYZ_PROFILE) -serverMod=@brutal-infected -dologs

## Print the server game server logs and exit
logs: require-dayz-server
	tail -n +1 "$(DAYZ_SRV_DIR)/$(DAYZ_PROFILE)/"script_*.log

## Print errors from the server game server logs and exit
errors: require-dayz-server
	grep -n '(E)' "$(DAYZ_SRV_DIR)/$(DAYZ_PROFILE)/"script_*.log || echo "No error-level logs found"

## Stop the running server (SIGINT) and wait for it to exit
stop: require-dayz-server
	tail -v --pid="$$(fuser -k -INT "$(DAYZ_SRV_DIR)/DayZServer" 2>/dev/null | tr -d ' ')" -f /dev/null
