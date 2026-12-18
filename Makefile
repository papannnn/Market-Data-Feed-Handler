# Thin wrapper around the CMake presets (CMakePresets.json).
#   make test                      build + run unit tests (debug)
#   make test FILTER=BookSide      only tests matching a regex
#   make asan / make tsan          tests under sanitizers
#   make bench                     build release + run benchmarks
#   make linux-test                run any target inside the Linux container
PRESET ?= debug
FILTER ?=
BUILD_DIR := build/$(PRESET)

.DEFAULT_GOAL := help
.PHONY: help build test asan tsan release bench clock diff clean distclean

help:
	@echo "make build | test | asan | tsan | release | bench | clock | diff | clean | distclean"
	@echo "  PRESET=<debug|release|asan|tsan>  (default: debug)"
	@echo "  FILTER=<regex>                    only run matching tests"
	@echo "  linux-<target>                    run <target> in the Linux container, e.g. make linux-test"

# Configure once per preset; ninja re-runs CMake by itself when CMakeLists change.
build/%/build.ninja:
	cmake --preset $*

build: $(BUILD_DIR)/build.ninja
	cmake --build --preset $(PRESET)

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure $(if $(FILTER),-R '$(FILTER)')

asan:
	@$(MAKE) --no-print-directory test PRESET=asan

tsan:
	@$(MAKE) --no-print-directory test PRESET=tsan

release:
	@$(MAKE) --no-print-directory build PRESET=release

bench: release
	build/release/bench/fh_bench $(if $(FILTER),--benchmark_filter='$(FILTER)')

clock: build/release/build.ninja
	cmake --build --preset release --target clock_probe
	build/release/bench/clock_probe

diff: build/release/build.ninja
	cmake --build --preset release --target differential_testing_ladder_vs_map
	build/release/bench/differential_testing_ladder_vs_map

clean:
	rm -rf $(BUILD_DIR)

distclean:
	rm -rf build

# Run any target inside the Linux (GCC 14) container: make linux-test, make linux-asan, ...
linux-%:
	scripts/dev.sh make $* PRESET=$(PRESET) FILTER='$(FILTER)'
