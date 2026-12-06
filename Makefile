CC ?= gcc
CFLAGS ?= -O2
CFLAGS += -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -pedantic -Isrc
LDFLAGS ?=

# SANITIZE=1 builds everything with AddressSanitizer and UBSan.
ifeq ($(SANITIZE),1)
CFLAGS += -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all
LDFLAGS += -fsanitize=address,undefined
endif

BUILD_DIR := build
TARGET := ls
LIB_SRCS := src/dir_ops.c src/file_info.c src/formatting.c src/sorting.c
LIB_OBJS := $(LIB_SRCS:src/%.c=$(BUILD_DIR)/%.o)
MAIN_OBJ := $(BUILD_DIR)/main.o
TEST_SRCS := $(wildcard tests/test_*.c)
TEST_BINS := $(TEST_SRCS:tests/%.c=$(BUILD_DIR)/%)
FORMAT_FILES := $(wildcard src/*.c src/*.h tests/*.c)

.PHONY: all build test test-one integration-test check format format-check lint sanitize \
	valgrind coverage clean help

all: build

build: $(TARGET)

$(TARGET): $(MAIN_OBJ) $(LIB_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.c $(wildcard src/*.h) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/test_%: tests/test_%.c $(LIB_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $< $(LIB_OBJS) $(LDFLAGS)

$(BUILD_DIR):
	mkdir -p $@

# Run every unit test. Tests are run from the project root.
test: $(TEST_BINS)
	@set -e; for t in $(TEST_BINS); do echo "== $$t"; ./$$t; done
	@echo "All unit tests passed."

# Run one unit test: make test-one T=sorting
test-one: $(BUILD_DIR)/test_$(T)
	./$(BUILD_DIR)/test_$(T)

integration-test: $(TARGET)
	./tests/integration.sh ./$(TARGET)

check: format-check lint test integration-test

format:
	clang-format -i $(FORMAT_FILES)

format-check:
	clang-format --dry-run --Werror $(FORMAT_FILES)

lint:
	cppcheck --enable=warning,performance,portability --error-exitcode=1 --inline-suppr \
		--suppress=missingIncludeSystem -D_DEFAULT_SOURCE -Isrc src tests

sanitize:
	$(MAKE) clean
	$(MAKE) SANITIZE=1 test integration-test

valgrind: $(TARGET) $(TEST_BINS)
	@set -e; for t in $(TEST_BINS); do \
		valgrind --leak-check=full --errors-for-leak-kinds=definite --error-exitcode=1 -q ./$$t; \
	done
	valgrind --leak-check=full --errors-for-leak-kinds=definite --error-exitcode=1 -q \
		./$(TARGET) -laR src > /dev/null

coverage:
	$(MAKE) clean
	$(MAKE) CFLAGS="-O0 -g --coverage" LDFLAGS="--coverage" test
	gcov -o $(BUILD_DIR) $(LIB_SRCS)

clean:
	rm -rf $(BUILD_DIR) $(TARGET) *.gcov

help:
	@echo "build             Build ./ls"
	@echo "test              Build and run all unit tests"
	@echo "test-one T=name   Run tests/test_<name>.c only"
	@echo "integration-test  Run ./ls against a generated directory tree"
	@echo "check             format-check + lint + test + integration-test"
	@echo "sanitize          Run tests under ASan and UBSan"
	@echo "valgrind          Run tests and ./ls under valgrind"
	@echo "coverage          Build with --coverage, run tests, write .gcov files"
