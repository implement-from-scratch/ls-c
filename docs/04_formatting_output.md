# Chapter 04: Formatting Output

If you run `/bin/ls`, you notice something immediately: it's neat.
Filenames are arranged in columns. They fit perfectly on your screen.

If you just `printf("%s\n")` every file, you get a single vertical list. That's fine for small directories, but terrible for `node_modules` with 500 folders.

We want a grid.

## The Grid Algorithm

To print a grid, we need to know:
1. How wide is the terminal window?
2. What is the longest filename in our list?

### Step 1: Terminal Width
The operating system can tell us the window size. We use `ioctl` (Input/Output Control).

```c example
#include <sys/ioctl.h>

struct winsize w;
ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
// w.ws_col is our width (e.g., 80 or 120 chars)
```

If we can't get the width (maybe we are piping output to a file), we usually default to 80.

### Step 2: Column Width
We iterate through all files we plan to print *before* printing anything. We find the maximum length.
Let's say the longest file is "documentation.md" (16 chars).
We probably want a column width of 16 + 2 (padding) = 18 chars.

### Step 3: Math
If terminal is 80 chars wide, and column width is 18:
`80 / 18 = 4.44` -> We can fit **4 columns**.

Now we just loop and print.
Print item 1, pad with spaces.
Print item 2, pad with spaces.
...
After item 4, print a newline `\n`.
Repeat.

## The Long Format (`-l`)

The grid is for compact viewing. The long format is for information density.
This requires aligning different fields.

```text
-rw-r--r--  1 user  group   4096 Jan 20 10:00 file1
drwxr-xr-x  2 user  group    128 Jan 21 11:30 dir1
```

Notice how the file sizes are right-aligned? "4096" lines up with "128".
To do this, we again need a "pre-flight" pass. We verify all files to find:
- Max link count width (digits)
- Max user name width
- Max group name width
- Max size width

Then `printf` format strings do the heavy lifting:
`printf("%-*s %*lld", width, string, size_width, size);`
(The `*` allows us to pass the width as an argument!)

## Pretty Colors

ANSI escape codes are magic strings that tell the terminal to change color.
They look like this: `\033[1;34m` (Bold Blue).

We want to color-code by file type.
- Directories: Blue (`S_ISDIR`)
- Executables: Green (`st_mode & S_IXUSR`)
- Symlinks: Magenta/Cyan (`S_ISLNK`)

**Important Implementation Note:**
Only print colors if the output is a terminal! If the user pipes `ls` to a textual file (`ls > output.txt`), they don't want weird escape codes in their text file.
We check `isatty(STDOUT_FILENO)` to decide whether to enable colors.

## Summary

Formatting is 90% preparation and 10% printing. You collect the data, calculate the geometry, and only then do you start writing unique characters to stdout.

We've covered identifying files, finding them, and printing them nicely. But there's one user expectation we haven't met yet: order. `ls` output is sorted. Ours is currently random (or rather, filesystem-order). Let's fix that.
