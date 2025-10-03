# Compiler and flags
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude
LDFLAGS = -lcurl -lyaml -larchive -lsqlite3 -lgit2

# Target executable
TARGET = weave

# Source files directories
SRCDIR = src
COREDIR = $(SRCDIR)/core
RECIPEDIR = $(SRCDIR)/recipe
UTILDIR = $(SRCDIR)/utils
DBDIR = $(SRCDIR)/db
CLIDIR = $(SRCDIR)/cli
INSPECTDIR = $(SRCDIR)/inspector

# Automatically find all .c source files
SOURCES = $(wildcard $(SRCDIR)/*.c) \
          $(wildcard $(COREDIR)/*.c) \
          $(wildcard $(RECIPEDIR)/*.c) \
          $(wildcard $(UTILDIR)/*.c) \
          $(wildcard $(DBDIR)/*.c) \
          $(wildcard $(CLIDIR)/*.c) \
          $(wildcard $(INSPECTDIR)/*.c)

# Object files are generated from source files
OBJECTS = $(SOURCES:.c=.o)

# Default rule: build the executable
all: $(TARGET)

# Rule to link the object files into the final executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "Build successful! Executable is './$(TARGET)'"

# Rule to compile source files into object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Rule for cleaning up build files
clean:
	rm -f $(TARGET) $(OBJECTS)
	@echo "Cleanup complete."

# Rule for a clean rebuild
rebuild: clean all

# System-wide installation rules
install: $(TARGET)
	sudo install -m 0755 $(TARGET) /usr/local/bin/

uninstall:
	sudo rm -f /usr/local/bin/$(TARGET)

# Phony targets are not files
.PHONY: all clean rebuild install uninstall
