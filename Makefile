# Convenience targets for Lumbra. The real build system is CMake; this just
# saves typing.   make | make test | make run | make shots

BUILD ?= build

.PHONY: all build test run preview shots diagrams icon format clean

all: build

build:
	cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD) -j

test: build
	./$(BUILD)/lumbra_tests

run: build
	./$(BUILD)/lumbra

preview: build
	./$(BUILD)/lumbra --mobile-preview

shots: build
	tools/capture_screenshots.sh

diagrams:
	tools/render_diagrams.sh

icon:
	python3 tools/make_icon.py

format:
	clang-format -i src/*/*.cpp src/*/*.hpp src/app/screens/*.cpp src/app/screens/*.hpp tests/*.cpp tests/*.hpp

clean:
	rm -rf $(BUILD)
