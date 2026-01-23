CC = gcc
CFLAGS = -Wall -Wextra -Werror -Isrc
SRCS = src/main.c src/dir_ops.c src/file_info.c src/formatting.c src/sorting.c
OBJS = $(SRCS:.c=.o)
TARGET = ls

# Validation: Address Sanitizer
SANITIZE_FLAGS = -fsanitize=address -g

.PHONY: all clean test debug

all: $(TARGET)

build: all

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)
	rm -f tests/*.o tests/test_basic tests/test_permissions tests/test_sorting

debug: CFLAGS += $(SANITIZE_FLAGS)
debug: all

# Test logic - manual compilation of test binaries linking against some src objects (but not main.o)
# We filter out src/main.o from the objects used for testing
TEST_OBJS = src/dir_ops.o src/file_info.o src/formatting.o src/sorting.o

test: $(TEST_OBJS)
	$(CC) $(CFLAGS) tests/test_basic.c $(TEST_OBJS) -o tests/test_basic
	$(CC) $(CFLAGS) tests/test_permissions.c $(TEST_OBJS) -o tests/test_permissions
	$(CC) $(CFLAGS) tests/test_sorting.c $(TEST_OBJS) -o tests/test_sorting
	@echo "Running Tests..."
	./tests/test_basic // requires some arguments or mocked env usually
	./tests/test_permissions
	./tests/test_sorting
	@echo "Tests Passed."
