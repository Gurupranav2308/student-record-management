CC     = gcc
CFLAGS = -std=c99 -Wall -Wextra -Wpedantic -O2
SRCS   = main.c student.c

ifeq ($(OS),Windows_NT)
    TARGET = student_manager.exe
    RM     = del /Q
else
    TARGET = student_manager
    RM     = rm -f
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS) student.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	$(RM) $(TARGET)
