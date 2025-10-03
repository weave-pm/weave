# Compiler and linkers settings
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude
LDFLAGS = -lcurl -lyaml -larchive -lgit2 -ljansson

# Target executable name
TARGET = weave

# Project structure
SRCDIR = src
COREDIR = $(SRCDIR)/core
RECIPEDIR = $(SRCDIR)/recipe
UTILDIR = $(SRCDIR)/utils
CLIDIR = $(SRCDIR)/cli
RECEIPTDIR = $(SRCDIR)/receipt
INSPECTDIR = $(SRCDIR)/inspector

# Automatically discover all .c source files
SOURCES = $(wildcard $(SRCDIR)/*.c) \
          $(wildcard $(COREDIR)/*.c) \
          $(wildcard $(RECIPEDIR)/*.c) \
          $(wildcard $(UTILDIR)/*.c) \
          $(wildcard $(CLIDIR)/*.c) \
          $(wildcard $(RECEIPTDIR)/*.c) \
          $(wildcard $(INSPECTDIR)/*.c)

# Generate object file names from source file names
OBJECTS = $(SOURCES:.c=.o)

# Default target: build the main executable
all: $(TARGET)

# Rule to link the final executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "Build successful! Executable is './$(TARGET)'"

# Generic rule to compile any .c file into a .o file
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Rule to clean up all generated files
clean:
	rm -f $(TARGET) $(OBJECTS)
	@echo "Cleanup complete."

# Rule for a fresh rebuild
rebuild: clean all

# Rules for system-wide installation and uninstallation
install: $(TARGET)
	sudo install -m 0755 $(TARGET) /usr/local/bin/

uninstall:
	sudo rm -f /usr/local/bin/$(TARGET)

# Declare targets that are not files
.PHONY: all clean rebuild install uninstall
