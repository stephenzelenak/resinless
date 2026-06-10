.PHONY: all debug release install clean test

all: debug

debug:
	cmake --preset linux-debug
	cmake --build --preset linux-debug

release:
	cmake --preset linux-release
	cmake --build --preset linux-release

install: release
	cmake --install build/linux-release

clean:
	rm -rf -v build/

test: debug
	ctest --test-dir build/linux-debug --output-on-failure
