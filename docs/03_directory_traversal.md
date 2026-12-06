# Chapter 03: Directory Traversal

We have our map (the directory) and our compass (`stat`). Now we need to walk the territory.

Directory traversal is the loop that powers `ls`. At its simplest, it's just "open, read, print, close". But when you add the `-R` (recursive) flag, it becomes a depth-first search of the file system tree.

## The Basic Loop

The system calls for directory handling are in `<dirent.h>`. They map almost 1:1 to the mental model we visualized in Chapter 1.

1.  `DIR *dir = opendir(path);`
2.  `struct dirent *entry = readdir(dir);`
3.  `closedir(dir);`

`readdir` is stateful. It returns a pointer to the next entry in the stream. When it hits the end of the directory list, it returns `NULL`.

A naive implementation looks like this:

```c example
DIR *dir = opendir(".");
struct dirent *entry;

while ((entry = readdir(dir)) != NULL) {
    printf("%s\n", entry->d_name);
}
closedir(dir);
```

If you run this, you'll see filenames. But you'll also see `.` and `..`.
- `.` represents the current directory.
- `..` represents the parent directory.

Unless we pass the `-a` flag (show all), we usually want to skip entries that start with a dot.

## Recursion: Down the Rabbit Hole

Things get interesting with `-R`. When we encounter a directory, we don't just print it, we need to pause, go inside, and list *that* directory too.

This is a classic recursive problem.

```text
Function ListDirectory(path):
   Open path
   For each item in path:
       Print item
       If item is a Directory AND item is not "." AND item is not "..":
           NewPath = path + "/" + item
           ListDirectory(NewPath)
   Close path
```

### The Pitfall: Infinite Loops
Remember handling `.` and `..`? If you recurse into `.` (current directory), you will call yourself with the same arguments forever. Stack overflow.
If you recurse into `..` (parent), you will go up the tree and potentially come back down.

**Rule #1 of Recursion in Filesystems**: NEVER recurse into `.` or `..`.

## Memory Management

Paths can get long. When we recurse, we are constructing new path strings:
`src` -> `src/utils` -> `src/utils/string_helpers`

We need to allocate memory for these strings carefully.
- **Stack allocation**: fast, but risk of overflow if paths are deep (`char path[PATH_MAX]`).
- **Heap allocation**: safer (`malloc`), but we must remember to `free` it, or we'll leak memory with every directory we visit.

For this project, using `snprintf` to safely construct paths into a fixed-size buffer (like 1024 or 4096 bytes) is usually acceptable and much simpler than dynamic string building, provided we check for truncation.

## Error Handling

What if `opendir` returns NULL?
It might be because:
1. Permission denied (EACCES) - we tried to look inside `/root` but we aren't root.
2. Not a directory (ENOTDIR) - the user typed `ls main.c`.
3. Does not exist (ENOENT) - typo.

We need to handle these gracefully. `perror()` is our friend here, but for `ls`, usually we just print an error to stderr and continue if possible (especially during recursion).

## Summary

We now have the ability to find every file in a tree.
- We know how to loop through a directory.
- We know how to spot subdirectories.
- We know how to `lstat` them to get metadata.

But if we just print them one by one, it looks messy. Next, we'll learn how to make it look professional.
