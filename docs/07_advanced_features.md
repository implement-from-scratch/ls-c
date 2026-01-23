# Chapter 07: Advanced Features

We have a working `ls`. It lists files, handles directories, sorts them, and shows permissions.
This final chapter adds the polish that makes the tool actually pleasant to use.

## Human Readable Sizes (`-h`)

In 1970, a 50,000 byte file was large. Today, we have terabyte drives.
Reading `145829102` bytes is hard. Is that 14 MB? 140 MB?

We want to display `139M` or `140MB`.

The algorithm is simple division:
1. If size < 1024, print as bytes (B).
2. If size < 1024^2, divide by 1024, print as Kilobytes (K).
3. If size < 1024^3, divide by 1024^2, print as Megabytes (M).
and so on.

We generally print with 1 decimal place if < 10, or 0 decimal places otherwise, to keep the string width consistent (e.g., "4.2K", "10K").

## Platform Specifics: macOS vs Linux

While Unix is standardized, there are quirks.
- **Timespec**: Linux uses `st_mtim.tv_nsec`. macOS (BSD) uses `st_mtimespec.tv_nsec`. We use preprocessor macros (`#ifdef __APPLE__`) to handle this portability info.
- **Block sizes**: The definition of strict block allocation can vary.

## Optimization

We discussed caching User IDs in Chapter 6. That's a classic optimization.
Another one is buffer sizing. When we print output, `printf` is buffered, but `write` is not. C's stdio handles most of this for us, which is why we use `printf` instead of raw `write` syscalls for a tool like `ls`.

## Dealing with Garbage

What if a filename contains a newline character? Yes, that is legal in Unix.
`touch "bad
file"`

If we print that raw, it breaks our beautifully aligned grid.
Robust implementations of `ls` will escape unprintable characters (replacing them with `?` or `\?`).
For this project, we assume filenames are generally sane, but it's a good edge case to be aware of.

## Final Thoughts

We've built a tool that interacts with the kernel, manages memory, formats complex data, and handles user recursion.
You've moved from "using magic incantations" to "understanding the machinery".

> "Unix is simple. It just takes a genius to understand its simplicity." — *Dennis Ritchie*.

(Though happily, it doesn't actually take a genius. It just takes reading the manual and writing the code.)

Go forth and list files.
