CXX_COMPILER ?= g++-16
CMAKE ?= cmake
BUILD_DIR ?= build
DEBUG_DIR ?= build-debug
CMAKE_FLAGS ?=

.PHONY: build debug test clean

build:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_CXX_COMPILER=$(CXX_COMPILER) $(CMAKE_FLAGS)
	$(CMAKE) --build $(BUILD_DIR) --parallel

debug:
	$(CMAKE) -S . -B $(DEBUG_DIR) -DCMAKE_BUILD_TYPE=Debug \
		-DCMAKE_CXX_COMPILER=$(CXX_COMPILER) $(CMAKE_FLAGS)
	$(CMAKE) --build $(DEBUG_DIR) --parallel

test: debug
	ctest --test-dir $(DEBUG_DIR) --output-on-failure

clean:
	rm -rf $(BUILD_DIR) $(DEBUG_DIR)
