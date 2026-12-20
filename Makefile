# kalg standalone build and host tests.
#
#   make                     build and run the host test
#   make lib                 build build/libkalg.a
#   make test                build and run the host test
#   make single-header       generate build/single-header/kalg.h
#   make check-single-header build and run the test against the single header
#   make test-all            test + check-single-header
#   make clean

CC ?= gcc
AR ?= ar
CFLAGS ?= -std=gnu11 -O2 -g
BUILD_DIR ?= build
KTYPES_INCLUDE ?= ../ktypes/include

KALG_CFLAGS := $(CFLAGS) -Wall -Wextra -Werror
KALG_CFLAGS += -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns
KALG_CFLAGS += -fno-stack-protector -fno-common -fno-pic -fno-pie
KALG_CFLAGS += -nostdinc -Iinclude -I$(KTYPES_INCLUDE) -MMD -MP

HOST_CFLAGS := -std=gnu11 -O2 -g -Wall -Wextra -Werror

LIB_SOURCES := kernel/slist.c kernel/hlist.c kernel/rbtree.c kernel/vec.c \
	kernel/ring.c kernel/bitset.c kernel/heap.c kernel/hash.c
LIB_OBJS := $(patsubst %.c,$(BUILD_DIR)/obj/%.c.o,$(LIB_SOURCES))
LIB := $(BUILD_DIR)/libkalg.a
TEST_CORE := $(BUILD_DIR)/obj/tests/test_kalg.c.o
TEST_SINGLE := $(BUILD_DIR)/obj/tests/test_kalg.single.o
PLATFORM := $(BUILD_DIR)/obj/tests/platform.c.o
TEST_BIN := $(BUILD_DIR)/kalg-test
SINGLE_TEST_BIN := $(BUILD_DIR)/kalg-single-test
DEPS := $(LIB_OBJS:.o=.d) $(TEST_CORE:.o=.d) $(TEST_SINGLE:.o=.d) \
	$(PLATFORM:.o=.d)

.PHONY: all lib test single-header check-single-header test-all check clean
.DEFAULT_GOAL := all

all: test

lib: $(LIB)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(LIB): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^

$(BUILD_DIR)/obj/%.c.o: %.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(KALG_CFLAGS) -c $< -o $@

single-header:
	CC="$(CC)" python3 tools/amalgamate.py

check-single-header: single-header $(PLATFORM)
	@mkdir -p $(dir $(TEST_SINGLE))
	$(CC) $(KALG_CFLAGS) -I$(BUILD_DIR)/single-header \
		-DKALG_IMPLEMENTATION -DKALG_SINGLE_HEADER \
		-c tests/test_kalg.c -o $(TEST_SINGLE)
	$(CC) -no-pie -o $(SINGLE_TEST_BIN) $(TEST_SINGLE) $(PLATFORM)
	./$(SINGLE_TEST_BIN)

$(TEST_BIN): $(LIB_OBJS) $(TEST_CORE) $(PLATFORM)
	@mkdir -p $(dir $@)
	$(CC) -no-pie -o $@ $(LIB_OBJS) $(TEST_CORE) $(PLATFORM)

$(TEST_CORE): tests/test_kalg.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(KALG_CFLAGS) -c $< -o $@

$(PLATFORM): tests/platform.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(HOST_CFLAGS) -MMD -MP -c $< -o $@

test-all: test check-single-header

check: test-all

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)
