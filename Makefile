# makefile for Virtual Memory Unit (MMU)
#
# usage: make

CC=gcc
CFLAGS=-Wall -std=c11 -g
TARGET=mmu
SRC=mmu.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET) $(TARGET).exe *.o *.obj output*.csv
