CC := gcc
CFLAGS ?= -Wall -Wextra -O2 -g -std=c11
CPPFLAGS += -Iinclude

SRC_DIR := src
BUILD_DIR := build
TARGET := http_server
WWW_DIR := www

SRCS := main.c $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))

.PHONY: all clean run setup test

all: setup $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking objects to create $(TARGET)..."
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@
	@echo "Build completed successfully."

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "Compiling $<..."
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

setup:
	@mkdir -p $(BUILD_DIR) $(WWW_DIR)
	@if [ ! -f $(WWW_DIR)/index.html ]; then \
		printf '%s\n' '<h1>HTTP server is running!</h1>' > $(WWW_DIR)/index.html; \
	fi
	@if [ ! -f $(WWW_DIR)/style.css ]; then \
		printf '%s\n' 'body { font-family: sans-serif; background-color: #f4f4f4; }' > $(WWW_DIR)/style.css; \
	fi
	@if [ ! -f $(WWW_DIR)/404.html ]; then \
		printf '%s\n' '<h1>404 Not Found</h1>' > $(WWW_DIR)/404.html; \
	fi

clean:
	@echo "Removing build files..."
	rm -rf $(BUILD_DIR) $(TARGET)

run: all
	@echo "Starting the server..."
	./$(TARGET)

test: all
	./test_server.sh
