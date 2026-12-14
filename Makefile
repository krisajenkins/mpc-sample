# Build Ringlet with the MPC Plugin Builder SDK.
#
#   make           build + validate        -> Ringlet/build/
#   make test      also run the SDK host simulator
#   make package   zip it                  -> dist/ringlet-<version>-mpc.zip
#
# Run inside `nix develop` (or with direnv), which provides python3, zig and $MPC_SDK.
# build.py rebuilds everything on each run, so make treats it as one step and
# only reruns it when a source file, plugin.json or the SDK changes.

PROJECT := Ringlet
SDK     := .sdk

# Named after the SDK's store path, so bumping the flake input forces a fresh copy.
SDK_STAMP := $(SDK)/.stamp-$(notdir $(MPC_SDK))
SRCS      := $(shell find $(PROJECT)/src -type f) $(PROJECT)/plugin.json
VERSION   := $(shell python3 -c 'import json; print(json.load(open("$(PROJECT)/plugin.json"))["version"])')
BUILT     := $(PROJECT)/build/.built
ZIP       := dist/ringlet-$(VERSION)-mpc.zip
HOST_SIM  := $(SDK)/.sdk-tools/host_sim
NATIVE    := $(PROJECT)/build/native/ringlet.$(if $(filter Darwin,$(shell uname -s)),dylib,so)

# Extra flags for build.py, e.g. make BUILD_FLAGS="--target arm64 --verbose"
BUILD_FLAGS ?=

# zig wants a writable cache; keep it inside the repo.
export ZIG_GLOBAL_CACHE_DIR ?= $(CURDIR)/.zig-cache

.DEFAULT_GOAL := build
.PHONY: build test package clean distclean

build: $(BUILT)

test: $(BUILT)
	$(HOST_SIM) $(NATIVE) test

package: $(ZIP)

# The SDK compiles host_sim into its own tree, so it needs a writable copy.
$(SDK_STAMP):
	@test -n "$(MPC_SDK)" || { echo "MPC_SDK is not set; run inside 'nix develop'" >&2; exit 1; }
	rm -rf $(SDK)
	cp -R $(MPC_SDK) $(SDK)
	chmod -R u+w $(SDK)
	touch $@

$(BUILT): $(SRCS) $(SDK_STAMP)
	python3 $(SDK)/tools/build.py $(PROJECT) $(BUILD_FLAGS)
	touch $@

$(ZIP): $(BUILT) $(PROJECT)/README.md
	python3 $(SDK)/tools/package.py $(PROJECT) --out $(@D)

clean:
	rm -rf $(PROJECT)/build dist

distclean: clean
	rm -rf $(SDK) .zig-cache
