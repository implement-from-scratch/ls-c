CC ?= gcc
# CFLAGS and LDFLAGS are for the user (make CFLAGS="-O0 -g"). Required flags
# live in ALL_CFLAGS so that overriding CFLAGS does not drop them.
CFLAGS ?= -O2
LDFLAGS ?=
ALL_CFLAGS := -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -pedantic -Isrc $(CFLAGS)
ALL_LDFLAGS := $(LDFLAGS)

# SANITIZE=1 builds everything with AddressSanitizer and UBSan.
ifeq ($(SANITIZE),1)
ALL_CFLAGS += -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all
ALL_LDFLAGS += -fsanitize=address,undefined
endif

BUILD_DIR := build
TARGET := ls
LIB_SRCS := src/dir_ops.c src/file_info.c src/formatting.c src/sorting.c
LIB_OBJS := $(LIB_SRCS:src/%.c=$(BUILD_DIR)/%.o)
MAIN_OBJ := $(BUILD_DIR)/main.o
TEST_SRCS := $(wildcard tests/test_*.c)
TEST_BINS := $(TEST_SRCS:tests/%.c=$(BUILD_DIR)/%)
FORMAT_FILES := $(wildcard src/*.c src/*.h tests/*.c)

.PHONY: all build test test-one integration-test check docs-check format format-check lint sanitize docker-check \
	valgrind coverage clean help

all: build

build: $(TARGET)

$(TARGET): $(MAIN_OBJ) $(LIB_OBJS)
	$(CC) $(ALL_CFLAGS) -o $@ $^ $(ALL_LDFLAGS)

$(BUILD_DIR)/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p $(@D)
	$(CC) $(ALL_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/test_%: tests/test_%.c $(LIB_OBJS)
	@mkdir -p $(@D)
	$(CC) $(ALL_CFLAGS) -o $@ $< $(LIB_OBJS) $(ALL_LDFLAGS)

# Run every unit test. Tests are run from the project root.
test: $(TEST_BINS)
	@set -e; for t in $(TEST_BINS); do echo "== $$t"; ./$$t; done
	@echo "All unit tests passed."

# Run one unit test: make test-one T=sorting
test-one: $(BUILD_DIR)/test_$(T)
	./$(BUILD_DIR)/test_$(T)

integration-test: $(TARGET)
	./tests/integration.sh ./$(TARGET)

check: format-check lint docs-check test integration-test

format:
	clang-format -i $(FORMAT_FILES)

format-check:
	clang-format --dry-run --Werror $(FORMAT_FILES)

lint:
	cppcheck --enable=warning,performance,portability --error-exitcode=1 --inline-suppr \
		--suppress=missingIncludeSystem -D_DEFAULT_SOURCE -Isrc src tests

# Code quoted in docs/ must match the source (see the script for the rules).
docs-check:
	python3 scripts/check_doc_snippets.py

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

# Run `make check` and `make sanitize` inside the Dockerfile's environment
# (Linux, same tools as CI). SYS_PTRACE lets LeakSanitizer run in a container.
DOCKER_IMAGE := ifs-ls-dev
docker-check:
	docker build -t $(DOCKER_IMAGE) .
	docker run --rm --cap-add=SYS_PTRACE -u "$$(id -u):$$(id -g)" -v "$(CURDIR)":/work \
		$(DOCKER_IMAGE) sh -c 'make check && make sanitize'

help:
	@echo "build             Build ./ls"
	@echo "test              Build and run all unit tests"
	@echo "test-one T=name   Run tests/test_<name>.c only"
	@echo "integration-test  Run ./ls against a generated directory tree"
	@echo "check             format-check + lint + docs-check + test + integration-test"
	@echo "docs-check        Code quoted in docs/ matches the source"
	@echo "sanitize          Run tests under ASan and UBSan"
	@echo "valgrind          Run tests and ./ls under valgrind"
	@echo "docker-check      Run check and sanitize in the Dockerfile's image"
	@echo "coverage          Build with --coverage, run tests, write .gcov files"
