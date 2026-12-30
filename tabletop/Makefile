CFLAGS = -std=c11 -Wall -Wextra -O2 -Isrc

test: build/test
	./build/test

build/test: src/app.c src/gfx.c sim/test.c src/app.h src/gfx.h
	mkdir -p build
	$(CC) $(CFLAGS) src/app.c src/gfx.c sim/test.c -lm -o $@
