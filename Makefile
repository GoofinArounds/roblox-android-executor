BUILD_DIR ?= build
CMAKE ?= cmake

.PHONY: all clean test

all:
	$(CMAKE) -S . -B $(BUILD_DIR)
	$(CMAKE) --build $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)

test:
	$(CMAKE) --build $(BUILD_DIR)
	ctest --test-dir $(BUILD_DIR)
