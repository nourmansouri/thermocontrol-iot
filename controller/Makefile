
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -Iinclude
SRC = $(wildcard src/*.c)
HEADERS = $(wildcard include/*.h)
LIBSRC = $(filter-out src/main.c,$(SRC))

all: thermocontrol.exe

thermocontrol.exe: $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $@

test: $(LIBSRC) ../tests/test_controller.c $(HEADERS)
	$(CC) $(CFLAGS) ../tests/test_controller.c $(LIBSRC) -o test_controller.exe

clean:
ifeq ($(OS),Windows_NT)
	cmd /C "if exist thermocontrol.exe del /Q thermocontrol.exe & if exist test_controller.exe del /Q test_controller.exe"
else
	rm -f thermocontrol.exe test_controller.exe
endif

.PHONY: all test clean
