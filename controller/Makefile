CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -Iinclude
TARGET  = thermocontrol.exe
SRC     = $(wildcard src/*.c)

all: $(TARGET)

$(TARGET): $(SRC) $(wildcard include/*.h)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	-del /Q $(TARGET)

.PHONY: all clean