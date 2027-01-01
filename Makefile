# Convenience targets for Lumbra. The real build system is CMake; this just
# saves typing.   make | make test | make run | make shots

BUILD ?= build

.PHONY: exercise all build test run preview shots diagrams icon format clean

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
	tools/smoke_pictures.sh pictures

diagrams:
	tools/render_diagrams.sh

icon:
	python3 tools/make_icon.py

format:
	clang-format -i src/*/*.cpp src/*/*.hpp src/app/screens/*.cpp src/app/screens/*.hpp tests/*.cpp tests/*.hpp

# Build and run one learning exercise:  make exercise N=3
exercise:
	@mkdir -p $(BUILD)
	@$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -g exercises/0$(N)_*.cpp -o $(BUILD)/exercise
	@$(BUILD)/exercise

clean:
	rm -rf $(BUILD)
