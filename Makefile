CC      ?= gcc
CFLAGS  ?= -O2 -std=c11 -Wall -Wextra -Iinclude
LDFLAGS ?=
LDLIBS ?= -lm

SRC_DIR := src
OBJ_DIR := build
TARGET  := femboy

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

.PHONY: all clean test sanitize

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

-include $(OBJS:.o=.d)

test: all
	python3 tests/run.py ./$(TARGET)

sanitize:
	$(MAKE) clean
	$(MAKE) CFLAGS="-O1 -g -std=c11 -Wall -Wextra -Iinclude -fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer" LDFLAGS="-fsanitize=address,undefined,float-cast-overflow" test
