# Chapter 02: Stat and Metadata

We know now that a directory is just a list of names and numbers. If we just wanted to print filenames, we'd be done. But `ls -l` is the gold standard. We want permissions, ownership, size, and time.

All of that lives in the inode. And to get it, we need to ask the kernel.

Enter `stat`.

## The `stat` System Call

`stat` is short for status. It's the primary way we extract metadata from a file.

In C, it looks like this:

```c example
#include <sys/stat.h>

struct stat file_info;
if (stat("main.c", &file_info) == -1) {
    perror("stat failed");
}
```

If that call succeeds, `file_info` is populated with a treasure trove of data. This structure is defined in `<sys/stat.h>`, and it's surprisingly standard across Unix-like systems.

Here are the key fields we care about for `ls`:

- `st_mode`: The file type and permissions.
- `st_nlink`: Number of hard links.
- `st_uid`: User ID of the owner.
- `st_gid`: Group ID of the owner.
- `st_size`: Total size in bytes.
- `st_mtime`: Time of last modification.

## The Tricky Bit: `st_mode`

Most fields are straightforward numbers. `st_size` is just an integer. Easy.

`st_mode` is different. It is a bitfield packed with information. It stores both **what** the file is (regular file? directory? symlink?) and **who** can touch it (permissions).

To make sense of it, we have to use bitwise masks.

### File Type
The high bits of `st_mode` tell us the file type. There are macros provided to help us check them:

```c example
if (S_ISREG(file_info.st_mode))  // Is it a regular file?
if (S_ISDIR(file_info.st_mode))  // Is it a directory?
if (S_ISLNK(file_info.st_mode))  // Is it a symbolic link?
```

We will need these to color-code our output later (blue for directories, etc.).

### Permissions
The lower bits allow us to deduce `rwx` permissions.
- `S_IRUSR`: Read permission for owner
- `S_IWUSR`: Write permission for owner
- `S_IXUSR`: Execute permission for owner

And similar constants exist for Group (`GRP`) and Others (`OTH`).

## Timestamps: A Brief History of Time

Unix keeps three timestamps for every file. You'll often hear them referred to as "atime", "mtime", and "ctime".

1. **atime (Access Time)**: When was the file content last read?
   *Updated when you `cat` or `grep` a file.*
2. **mtime (Modification Time)**: When was the file content last modified?
   *Updated when you save changes in an editor.*
3. **ctime (Change Time)**: When was the inode metadata last changed?
   *Updated when you `chmod` or `chown`.*

Common misconception: `ctime` is Creation Time. **It is not.** Unix filesystems generally do not track when a file was born. They track when it was last changed.

For `ls` (standard sort), we care about `mtime`.

## `stat` vs `lstat`

Here is a trap that catches almost everyone writing `ls` for the first time.

Symbolic links (symlinks) are files that point to other files.
If you have `mylink -> target_file`:

- calling `stat("mylink")` follows the link and gives you info about `target_file`.
- calling `lstat("mylink")` looks at the link itself and gives you info about `mylink`.

When specificying `ls -l`, we usually want to see the link itself (and where it points). So we should almost always use `lstat` when iterating directories, otherwise we might get confused by links pointing to nowhere or loops.

## Wrapping Up

We have the theory. We know that `opendir` gives us names, and `lstat` gives us details.

The implementation bundles everything it learns about one file into a single struct (`src/file_info.h`):

```c
typedef struct {
    char *name;              // Basename of the file
    char *path;              // Full path (relative to logic start)
    struct stat stats;       // Raw stat data
    char permission_str[12]; // rwxr-xr-x style string (plus null + misc)
    char *owner_name;        // Cached owner name
    char *group_name;        // Cached group name
    char *link_target;       // If symlink, where it points (NULL otherwise)
    bool is_hidden;
} FileInfo;
```

This separation ensures our code stays sane. First gather data, then format it.

> "The only way to learn a new programming language is by writing programs in it.", *The C Programming Language*, Kernighan and Ritchie.

We are writing C. We are close to the metal. It's time to traverse some directories.
