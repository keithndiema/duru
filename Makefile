# Convenience targets for Alba. The real build system is CMake; this just
# saves typing.   make | make test | make run | make shots

BUILD ?= build

.PHONY: all build test run preview shots diagrams icon format clean

all: build

build:
	cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD) -j

test: build
	./$(BUILD)/alba_tests

run: build
	./$(BUILD)/alba

preview: build
	./$(BUILD)/alba --mobile-preview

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
