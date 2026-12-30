TARGET = spy_arrow
BUILD_DIR = build

SOURCES = $(wildcard src/*.c)
OBJECTS = $(SOURCES:src/%.c=$(BUILD_DIR)/%.o)
TEST_SOURCES = tests/test_game.c src/game.c src/stage.c
STAGES = $(sort $(wildcard stages/*.txt))

CFLAGS = -std=c11 -Wall -Wextra -O2 -MMD -MP

ifeq ($(shell uname -s),Darwin)
RAYLIB_DIR ?= $(shell brew --prefix raylib)
LDLIBS = -lraylib
else
LDLIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

ifneq ($(RAYLIB_DIR),)
CPPFLAGS += -I$(RAYLIB_DIR)/include
LDFLAGS += -L$(RAYLIB_DIR)/lib
endif

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/test_game: $(TEST_SOURCES) $(wildcard src/*.h) | $(BUILD_DIR)
	$(CC) -std=c11 -Wall -Wextra -g -o $@ $(TEST_SOURCES)

$(BUILD_DIR):
	mkdir -p $@

run: $(TARGET)
	./$(TARGET)

test: $(BUILD_DIR)/test_game
	./$(BUILD_DIR)/test_game $(STAGES)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(OBJECTS:.o=.d)

.PHONY: all run test clean
