.PHONY: all debug release install clean test \
        clang-debug clang-release clang-test \
        gcc-debug gcc-release gcc-test

all: debug

# Default development workflow: Clang
debug: clang-debug

release: clang-release

test: clang-test

install: clang-release
	cmake --install build/linux-clang-release

clang-debug:
	cmake --preset linux-clang-debug
	cmake --build --preset linux-clang-debug

clang-release:
	cmake --preset linux-clang-release
	cmake --build --preset linux-clang-release

clang-test: clang-debug
	ctest --test-dir build/linux-clang-debug --output-on-failure

gcc-debug:
	cmake --preset linux-gcc-debug
	cmake --build --preset linux-gcc-debug

gcc-release:
	cmake --preset linux-gcc-release
	cmake --build --preset linux-gcc-release

gcc-test: gcc-debug
	ctest --test-dir build/linux-gcc-debug --output-on-failure

clean:
	rm -rf -v build/
