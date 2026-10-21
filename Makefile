.PHONY: all debug release install clean test \
        clang-debug clang-release clang-test \
        gcc-debug gcc-release gcc-test

all: debug

GXX ?= g++

# Default development workflow: Clang
debug: clang-debug

release: clang-release

test: clang-test

install: gcc-release
	cmake --install build/unix-gcc-release

clang-debug:
	cmake --preset unix-clang-debug
	cmake --build --preset unix-clang-debug

clang-release:
	cmake --preset unix-clang-release
	cmake --build --preset unix-clang-release

clang-test: clang-debug
	ctest --test-dir build/unix-clang-debug --output-on-failure

gcc-debug:
	cmake --preset unix-gcc-debug -DCMAKE_CXX_COMPILER=$(GXX)
	cmake --build --preset unix-gcc-debug

gcc-release:
	cmake --preset unix-gcc-release -DCMAKE_CXX_COMPILER=$(GXX)
	cmake --build --preset unix-gcc-release

gcc-test: gcc-debug
	ctest --test-dir build/unix-gcc-debug --output-on-failure

clean:
	rm -rf -v build/
