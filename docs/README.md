# ls-c Documentation

Read the chapters in order. Each one explains one layer of `ls` and points to
the source file that implements it.

## Part 1: Filesystem Basics

1. [Understanding Filesystems](./01_understanding_filesystems.md): inodes, directory entries, and why a filename is only a map entry.
2. [Stat and Metadata](./02_stat_and_metadata.md): the `stat` structure, `st_mode`, and timestamps (`src/file_info.c`).

## Part 2: Building ls

3. [Directory Traversal](./03_directory_traversal.md): reading directories with `scandir` and recursing for `-R` (`src/dir_ops.c`, `src/main.c`).
4. [Formatting Output](./04_formatting_output.md): the grid layout, the `-l` long format, and colors (`src/formatting.c`).
5. [Sorting Algorithms](./05_sorting_algorithms.md): `qsort` comparators for `-t` and `-r` (`src/sorting.c`).

## Part 3: Details

6. [Permissions and Modes](./06_permissions_and_modes.md): building the `rwxr-xr-x` string, including setuid, setgid, and sticky bits (`src/file_info.c`).
7. [Advanced Features](./07_advanced_features.md): `-h` sizes, macOS versus Linux differences, and optimizations (`src/formatting.c`, `src/sorting.c`).
