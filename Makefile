# rice-qt6 - Qt 6 platform theme and widget style (C++, CMake).
# Needs rice-colors and rice-ini installed (found with pkg-config); set PKG_CONFIG_PATH
# if they live outside the default search path. `make help` lists the targets.

PREFIX ?= $(HOME)/.local
BUILD_DIR ?= .build
CMAKE ?= cmake
CTEST ?= ctest
CLANG_FORMAT ?= clang-format
CLANG_TIDY ?= clang-tidy
BEAR ?= bear

SOURCES := $(sort $(wildcard src/*/*.cpp src/*/*.h src/*/*/*.cpp src/*/*/*.h tests/*.cpp tests/*.h))
VERSION := $(shell cat VERSION)

.DEFAULT_GOAL := help
.PHONY: help build test check install uninstall fmt format-check lint compdb clean release-plan release-patch release-minor release-major

help:
	@printf '%s\n' \
		'rice-qt6 $(VERSION)' \
		'  build         Configure and compile into $(BUILD_DIR)/' \
		'  test          Run the tests (offscreen); RICE_RENDER_DIR=<dir> also writes PNGs' \
		'  check         format-check, test, lint' \
		'  install       Install under PREFIX (default ~/.local); DESTDIR is honored' \
		'  uninstall     Remove what install put under PREFIX' \
		'  fmt           Format sources with clang-format' \
		'  format-check  Fail if a source is not formatted' \
		'  lint          Run clang-tidy over src/ (writes compile_commands.json first)' \
		'  compdb        Write compile_commands.json with bear (for clangd and clang-tidy)' \
		'  release-plan  Show the next patch release without changing anything' \
		'  release-patch|minor|major  Check, bump VERSION, sign the tag, push (see scripts/release)' \
		'  clean         Remove $(BUILD_DIR)/ and compile_commands.json' \
		'Variables: PREFIX BUILD_DIR DESTDIR PKG_CONFIG_PATH'

$(BUILD_DIR)/build.ninja:
	$(CMAKE) -S . -B "$(BUILD_DIR)" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX="$(PREFIX)"

build: $(BUILD_DIR)/build.ninja
	$(CMAKE) --build "$(BUILD_DIR)"

test: build
	$(CTEST) --test-dir "$(BUILD_DIR)" --output-on-failure

install: build
	$(CMAKE) -DCMAKE_INSTALL_PREFIX="$(PREFIX)" "$(BUILD_DIR)" >/dev/null
	$(CMAKE) --install "$(BUILD_DIR)"

uninstall: $(BUILD_DIR)/build.ninja
	xargs rm -f -- < "$(BUILD_DIR)/install_manifest.txt"

fmt:
	$(CLANG_FORMAT) -i $(SOURCES)

format-check:
	$(CLANG_FORMAT) --dry-run --Werror $(SOURCES)

compdb: $(BUILD_DIR)/build.ninja
	$(CMAKE) --build "$(BUILD_DIR)" --target clean
	$(BEAR) --output compile_commands.json -- $(CMAKE) --build "$(BUILD_DIR)"
	@sed -i "/-mno-direct-extern-access/d" compile_commands.json  # a GCC-built Qt flag clang rejects

lint: compdb
	$(CLANG_TIDY) --config-file=.clang-tidy -p . $(sort $(wildcard src/*/*.cpp src/*/*/*.cpp))

check: format-check test lint

# Cuts the next release; see scripts/release --help. Needs the release key: export GNUPGHOME first.
release-plan:
	@bash scripts/release patch --plan $(RELEASE_ARGS)

release-patch release-minor release-major: release-%:
	@bash scripts/release $* $(RELEASE_ARGS)

clean:
	rm -rf -- "$(BUILD_DIR)" compile_commands.json
