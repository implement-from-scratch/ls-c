# Unix `ls` Command in Pure C

**"Everything is a file, but not everything is presented equally."**

A precision-engineered, from-scratch implementation of the Unix `ls` command in pure C. Built with a focus on systems programming excellence, modular architecture, and deep filesystem introspection.

## The Philosophy

Modern command-line tools often hide the complex dance between the kernel and the user space. `ls-c` strips away the abstraction. It is designed not just to list files, but to serve as a reference implementation for how Unix metadata is extracted, buffered, and projected onto the terminal.

### Key Engineering Pillars
- **Strict Lint Compliance**: Zero-warning policy with `cppcheck` and `clang-format`.
- **Memory Integrity**: Verified leak-free performance via `valgrind` and AddressSanitizer.
- **Thread-Safety Aware**: Utilizes modern primitives like `scandir` and `localtime_r` to ensure robustness in concurrent environments.
- **Coverage Driven**: Comprehensive unit and integration test suites with CI-integrated coverage reporting.

## Architectural Blueprint

The codebase is strictly modular, separating the concerns of the filesystem, the data model, and the view layer.

```text
+-------------------------+
| main.c                  |
| parse flags, then for   |
| each path (-R recurses) |
+-------------------------+
             |
             v
+-------------------------+       +-------------------------+
| dir_ops.c               |------>| file_info.c             |
| scandir() reads the     |       | lstat(), owner, group,  |
| directory entries       |       | mode string             |
+-------------------------+       +-------------------------+
             |
             v
+-------------------------+
| sorting.c               |
| qsort by name or by     |
| mtime (-t), -r reverses |
+-------------------------+
             |
             v
+-------------------------+
| formatting.c            |
| grid or -l columns,     |
| colors, -h sizes        |
+-------------------------+
```

## Capabilities

| Feature | Implementation | Engineering Note |
| :--- | :--- | :--- |
| **Long Format** | `-l` | Detailed permission, ownership, and link resolution. |
| **Recursion** | `-R` | Depth-first traversal with path preservation. |
| **Sorting** | `-t`, `-r` | `qsort` comparators for modification time and name. |
| **Human Readable** | `-h` | Context-aware scale selection (B, K, M, G, T). |
| **Color Projection** | Autodetect | tty-aware ANSI styling for directories, links, and executables. |

## Technical Deep-Dives

The project includes an extensive educational curriculum documentation in `docs/`:

1.  **[Filesystem Fundamentals](docs/01_understanding_filesystems.md)**: The relationship between dentries, inodes, and user-space tools.
2.  **[Metadata & Stat](docs/02_stat_and_metadata.md)**: Decoding the `stat` structure and Unix permissions.
3.  **[Traversal Logic](docs/03_directory_traversal.md)**: Moving from `readdir` to `scandir` for safer discovery.
4.  **[Formatting Theory](docs/04_formatting_output.md)**: Grid math and terminal width orchestration.
5.  **[Comparator Design](docs/05_sorting_algorithms.md)**: Implementing efficient qsort-compatible comparison functions.
6.  **[Permissions and Modes](docs/06_permissions_and_modes.md)**: Building the mode string, including setuid, setgid, and sticky bits.
7.  **[Advanced Features](docs/07_advanced_features.md)**: Human readable sizes and macOS versus Linux differences.

## Memory Layout

Every directory listing is a `FileList` that owns an array of pointers to
heap-allocated `FileInfo` records. Each `FileInfo` owns its strings.

```
FileList (heap)               FileInfo * array (heap)
+------------------+          +-----------+
| files    --------+--------> | [0]  -----+----> FileInfo (heap)
| count    = n     |          | [1]  -----+--+   +----------------------+
| capacity >= n    |          | ...       |  |   | name   -> "a.txt"    |  strdup
+------------------+          +-----------+  |   | path   -> "dir/a.txt"|  strdup
                                             |   | stats  (struct stat) |  inline
                                             |   | permission_str[12]   |  inline
                                             |   | owner_name -> "user" |  strdup
                                             |   | group_name -> "staff"|  strdup
                                             |   | link_target -> NULL  |  or strdup
                                             |   | is_hidden            |
                                             |   +----------------------+
                                             +--> FileInfo ...
```

`free_file_list` frees each `FileInfo` (and its strings), then the pointer
array, then the `FileList`. Sorting swaps only the pointers, never the records.

## Building and Testing

Requires a C11 compiler and `make` on Linux or macOS. CI runs on Ubuntu.

```bash
make build                # ./ls
make test                 # unit tests in tests/test_*.c
make test-one T=sorting   # one unit test
make integration-test     # run ./ls against a generated tree
make check                # format-check, cppcheck, unit and integration tests
make sanitize             # tests under ASan and UBSan
make valgrind             # tests and ./ls under valgrind
make docker-check         # check and sanitize inside the Dockerfile's image (Linux, CI tools)
```

Tooling: `clang-format` (see `.clang-format`), `cppcheck`, ASan/UBSan,
`valgrind`, and `gcov` (`make coverage`).

*Part of the [implement-from-scratch](https://github.com/implement-from-scratch) series.*
