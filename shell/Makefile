CC      := gcc
CFLAGS  := -Wall -Wextra -O2 -g
TARGET  := sh
SRCS    := main.c sh.c

all: $(TARGET)

$(TARGET): $(SRCS) sh.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
