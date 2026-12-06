# Tests

- `test_*.c`: unit tests. Each file is a standalone program that links against
  the library objects (everything in `src/` except `main.c`) and uses `assert`.
- `integration.sh`: builds a temporary directory tree and checks the output and
  exit status of `./ls` for each supported flag.

```bash
make test                # all unit tests
make test-one T=sorting  # only tests/test_sorting.c
make integration-test    # integration.sh against ./ls
make sanitize            # unit and integration tests under ASan and UBSan
make valgrind            # unit tests and ./ls under valgrind
```

Tests are run from the project root; `test_basic` reads `Makefile` and `src/`.
