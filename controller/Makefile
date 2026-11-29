CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -Iinclude
TARGET  = thermocontrol.exe
TEST    = test_controller.exe
SRC     = $(wildcard src/*.c)
LIBSRC  = $(filter-out src/main.c,$(SRC))
HEADERS = $(wildcard include/*.h)

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

# make test : compile les tests (on les lance ensuite avec .\test_controller.exe)
test: $(LIBSRC) ../tests/test_controller.c $(HEADERS)
	$(CC) $(CFLAGS) ../tests/test_controller.c $(LIBSRC) -o $(TEST)

clean:
	-del /Q $(TARGET) $(TEST)

.PHONY: all test clean