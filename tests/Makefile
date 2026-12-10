CC := $(CROSS_COMPILE)gcc

CFLAGS = 
LDFLAGS = -static

all: buttontest

buttontest: buttontest.c
	$(CC) $(CFLAGS) -o buttontest buttontest.c $(LDFLAGS)
	
clean:
	rm buttontest.o buttontest
