TARGET = spy_arrow
BUILD_DIR = build

SOURCES = $(wildcard src/*.c)
OBJECTS = $(SOURCES:src/%.c=$(BUILD_DIR)/%.o)
GAME_TEST_SOURCES = tests/test_game.c src/game.c src/stage.c
SAVE_TEST_SOURCES = tests/test_save.c src/progress.c src/settings.c src/save_file.c src/stage_list.c src/stage.c
TEST_CFLAGS = -std=c11 -Wall -Wextra -g
STAGES = $(sort $(wildcard stages/*.txt))

CFLAGS = -std=c11 -Wall -Wextra -O2 -MMD -MP

ifeq ($(shell uname -s),Darwin)
RAYLIB_VERSION = 5.5
RAYLIB_NAME = raylib-$(RAYLIB_VERSION)_macos
RAYLIB_URL = https://github.com/raysan5/raylib/releases/download/$(RAYLIB_VERSION)/$(RAYLIB_NAME).tar.gz
RAYLIB_DIR = vendor/$(RAYLIB_NAME)
RAYLIB_LIBRARY = $(RAYLIB_DIR)/lib/libraylib.a
LDLIBS = $(RAYLIB_LIBRARY) -framework Cocoa -framework OpenGL -framework IOKit \
	-framework CoreVideo -framework CoreAudio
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

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR) $(RAYLIB_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/test_game: $(GAME_TEST_SOURCES) $(wildcard src/*.h) | $(BUILD_DIR)
	$(CC) $(TEST_CFLAGS) -o $@ $(GAME_TEST_SOURCES)

$(BUILD_DIR)/test_save: $(SAVE_TEST_SOURCES) $(wildcard src/*.h) | $(BUILD_DIR)
	$(CC) $(TEST_CFLAGS) -o $@ $(SAVE_TEST_SOURCES)

ifneq ($(RAYLIB_NAME),)
$(RAYLIB_LIBRARY):
	mkdir -p vendor
	curl -fL -o vendor/raylib.tar.gz $(RAYLIB_URL)
	tar -xzf vendor/raylib.tar.gz -C vendor
endif

$(BUILD_DIR):
	mkdir -p $@

run: $(TARGET)
	./$(TARGET)

test: $(BUILD_DIR)/test_game $(BUILD_DIR)/test_save
	./$(BUILD_DIR)/test_game $(STAGES)
	./$(BUILD_DIR)/test_save

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(OBJECTS:.o=.d)

.PHONY: all run test clean
