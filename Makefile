CC      := gcc
ifeq ($(OS),Windows_NT)
EXE        := .exe
PLAT_FLAGS :=
else
EXE        :=
PLAT_FLAGS := -D_POSIX_C_SOURCE=200809L
endif

CFLAGS  := -std=c99 $(PLAT_FLAGS) -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude
LDFLAGS := -lm

CORE_SRCS := \
	src/rng.c \
	src/term.c \
	src/player.c \
	src/boss_catalog.c \
	src/boss_gen.c \
	src/boss_ai.c \
	src/world.c \
	src/render.c \
	src/game.c

CORE_OBJS := $(CORE_SRCS:.c=.o)
MAIN_OBJ  := src/main.o
TEST_OBJ  := tests/test_gg.o

TARGET      := gg$(EXE)
TEST_TARGET := test_gg$(EXE)

.PHONY: all debug test run clean

all: $(TARGET)

debug: CFLAGS := -std=c99 $(PLAT_FLAGS) -Wall -Wextra -Wpedantic -Werror -g -O0 -Iinclude
debug: clean $(TARGET)

$(TARGET): $(CORE_OBJS) $(MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_TARGET): $(CORE_OBJS) $(TEST_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

test: $(TEST_TARGET)
	./$(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(CORE_OBJS) $(MAIN_OBJ) $(TEST_OBJ) $(TARGET) $(TEST_TARGET)
