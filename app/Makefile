CC := $(CROSS_COMPILE)gcc

CFLAGS =
LDFLAGS = -static

all: rhythm

rhythm: rhythm.c
	$(CC) $(CFLAGS) -o rhythm rhythm.c $(LDFLAGS)

clean:
	rm rhythm
