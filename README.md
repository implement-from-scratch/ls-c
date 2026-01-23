# ls-c

A from scratch implementation of the Unix ls command in pure C.

## What This Is

This is an educational implementation of ls that demonstrates filesystem operations, directory traversal, and Unix metadata handling. Built as part of the implement-from-scratch project.

## Building

```bash
make
```

## Running

```bash
./ls [options] [directory]
```

## Options

- `-l`    long format
- `-a`    show hidden files
- `-R`    recursive
- `-t`    sort by modification time
- `-r`    reverse sort
- `-h`    human readable sizes

## Learning Path

Work through the documentation in order:
1. Understanding Filesystems
2. Stat and Metadata  
3. Directory Traversal
4. Formatting Output
5. Sorting Algorithms
6. Permissions and Modes
7. Advanced Features

## Architecture

The project is modularized into four core components: `dir_ops` for traversal logic, `file_info` for metadata extraction, `sorting` for ordering logic, and `formatting` for presentation. The `main` module orchestrates these components, parsing arguments and managing the program flow.

## Testing

```bash
make test
```

## License

MIT
