# Chapter 06: Permissions and Modes

The string `drwxr-xr-x` is iconic. It's concise, dense, and tells you exactly who is allowed to do what. But generating it from a raw integer (`st_mode`) requires understanding the bitwise logic of Unix permissions.

## The Triad: User, Group, Other

Unix permissions are broken into three sets of three bits.
1. **User (Owner)**
2. **Group**
3. **Others (Everyone Else)**

Each set has three capabilities:
- **r**ead (4)
- **w**rite (2)
- e**x**ecute (1)

So octal `755` means:
- User: 7 (4+2+1) -> `rwx`
- Group: 5 (4+0+1) -> `r-x`
- Other: 5 (4+0+1) -> `r-x`

## Generating the String

We need to build a 10-character string (plus a null terminator).
`[Type][User][Group][Other]`

### 1. The File Type (Char 0)
The first character tells us what the file is.
- `d` directory
- `-` regular file
- `l` symbolic link
- `b` block device
- `c` character device
- `p` FIFO (pipe)
- `s` socket

We check this using the `S_ISDIR`, `S_ISLNK`, etc. macros we met in Chapter 2.

### 2. The Permission Bits (Chars 1-9)
We check each bit mask manually.

```c
// User permissions
if (mode & S_IRUSR) {
    str[1] = 'r';
}
if (mode & S_IWUSR) {
    str[2] = 'w';
}
if (mode & S_IXUSR) {
    str[3] = 'x';
}
```

The string starts as `"----------"`, so a bit that is not set leaves its `-` in place.

And repeat for Group (`S_IRGRP`...) and Other (`S_IROTH`...).

### Special Bits: SUID, SGID, Sticky

It gets slightly more complex.
- **SetUID (`s`)**: If a file is executable AND has the SetUID bit set, it runs with the permissions of the *owner*, not the *runner*. This is how `sudo` works. It's marked by replacing the user 'x' with 's'.
- **SetGID (`s`)**: Similar for groups. Or on directories, it forces new files created inside to inherit the group ID.
- **Sticky Bit (`t`)**: Used on shared directories like `/tmp`. It prevents users from deleting each other's files. Marked by replacing the other 'x' with 't'.

We need logic to handle these overrides:

```c
// setuid
if (mode & S_ISUID) {
    str[3] = (mode & S_IXUSR) ? 's' : 'S';
}
```

A capital `S` means the bit is set but the file is not executable, which is usually a mistake.

## Ownership

The inode gives us `st_uid` (User ID, e.g., 1000) and `st_gid` (Group ID, e.g., 1000).
Humans don't know who User 1000 is. We want names.

We use the system database:
- `getpwuid(uid)` -> returns a `struct passwd*` containing the username.
- `getgrgid(gid)` -> returns a `struct group*` containing the group name.

**Performance Note**: These calls might read `/etc/passwd` or query LDAP. Doing this for 10,000 files can be slow. A production `ls` might cache these results (memoization), but for our project, calling them directly is acceptable simplicity.

## Security Context

This chapter is critical because `ls` is often the first tool an admin uses to debug security issues. "Why can't I edit this config file?" `ls -l` reveals "Oh, it's owned by root and I don't have write access."

We aren't just printing characters; we are reporting on the security boundaries of the operating system. Accuracy is paramount.
