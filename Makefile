# Compiler and Flags
CC      := gcc
CFLAGS  := -Iinclude -Wall -Wextra -g

# Directories
SRC_DIR := src
OBJ_DIR := obj
BIN_EXE := uart

# Files
SRCS    := $(wildcard $(SRC_DIR)/*.c)
OBJS    := $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

# Default target
all: $(BIN_EXE)

# Link the executable
$(BIN_EXE): $(OBJS)
	$(CC) $(OBJS) -o $@

# Compile source files to object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Create the object directory if it doesn't exist
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Clean up
clean:
	rm -rf $(OBJ_DIR) $(BIN_EXE)

.PHONY: all clean