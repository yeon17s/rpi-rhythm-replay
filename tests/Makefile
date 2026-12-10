CC := $(CROSS_COMPILE)gcc

CFLAGS = 
LDFLAGS = -static

all: buttontest buzzertest matrixtest

buttontest: buttontest.c
	$(CC) $(CFLAGS) -o buttontest buttontest.c $(LDFLAGS)
buzzertest: buzzertest.c
	$(CC) $(CFLAGS) -o buzzertest buzzertest.c $(LDFLAGS)
matrixtest: matrixtest.c
	$(CC) $(CFLAGS) -o matrixtest matrixtest.c $(LDFLAGS)
	
clean:
	rm buttontest.o buttontest buzzertest.o buzzertest matrixtest.o matrixtest
