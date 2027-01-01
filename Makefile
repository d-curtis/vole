# -isystem (rather than -I) silences warnings from third-party headers.
# TB_OPT_ATTR_W=32 makes termbox2 colours wide enough for 24-bit RGB. Every file must agree on
# it, so run `make clean` after changing it.
CFLAGS = -std=gnu11 -Wall -Wextra -Wconditional-uninitialized -g -isystem vendor -DTB_OPT_ATTR_W=32 -MMD
# Runtime checks for undefined behaviour. Adding `address` would catch memory bugs too, but
# Apple clang 17's AddressSanitizer hangs at startup on macOS 27; retry it after an Xcode update.
SAN = -fsanitize=undefined

# Every src/*.c is picked up automatically. Tests link against all of them except main.c.
LIB_OBJS = $(patsubst src/%.c,build/%.o,$(filter-out src/main.c,$(wildcard src/*.c)))

TARGET := vl

all: build/vl

run: build/vl
	./build/vl

test: build/test
	./build/test

build/vl: build/main.o $(LIB_OBJS)
	$(CC) $(SAN) -o $@ $^ -lm

build/test: build/test.o $(LIB_OBJS)
	$(CC) $(SAN) -o $@ $^ -lm

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(SAN) -c -o $@ $<

build/%.o: tests/%.c | build
	$(CC) $(CFLAGS) $(SAN) -Isrc -c -o $@ $<

build:
	mkdir -p build

clean:
	rm -rf build

attach:
	@if [ "$$(uname)" == "Darwin" ]; then \
		lldb --attach-name $(TARGET); \
	else \
		gdb -p $$(pidof $(TARGET)); \
	fi

.PHONY: all run test clean

# Compiler-generated header dependencies, so editing a .h rebuilds its users.
-include $(wildcard build/*.d)
