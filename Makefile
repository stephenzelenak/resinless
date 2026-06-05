.PHONY: all debug release install clean

all: debug

debug:
	cmake --preset debug
	cmake --build --preset debug

release:
	cmake --preset release
	cmake --build --preset release

install: release
	cmake --install build/release

clean:
	rm -rf -v build/
