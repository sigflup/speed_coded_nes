
CC = gcc
CFLAGS = `sdl-config --cflags` -O6  -DEXEC6502 -DLSB_FIRST -ggdb -DDEBUG
LDFLAGS = `sdl-config --libs` -ggdb

OBJS= main.o ppu.o M6502.o Debug.o mmap.o io.o

nes: ${OBJS}
	${CC} -o nes ${OBJS} ${LDFLAGS}

%.o: %.c
	${CC} -c ${CFLAGS} -o $@ $<

clean:
	rm -f nes nes.core ${OBJS}
