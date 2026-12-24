CC      = gcc
CFLAGS  = -O2 -Wall -Wextra -Iinclude
SRCS    = src/main.c src/huffman.c src/heap.c src/bitio.c
TARGET  = build/huffz.exe

all: $(TARGET)

$(TARGET): $(SRCS)
	@if not exist build mkdir build
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

test: $(TARGET)
	@if not exist out mkdir out
	$(TARGET) -c samples/test.txt out/test.huffz
	$(TARGET) -d out/test.huffz out/decoded.txt

clean:
	@if exist build rmdir /s /q build
	@if exist out rmdir /s /q out