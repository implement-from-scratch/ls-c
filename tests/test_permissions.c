#include "file_info.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

// Define macros if not present (host system dependent)
#ifndef S_IRUSR
    #define S_IRUSR 0400
#endif
#ifndef S_IWUSR
    #define S_IWUSR 0200
#endif
#ifndef S_IXUSR
    #define S_IXUSR 0100
#endif

static void test_formatting(void)
{
    char buf[12];

    // Test 1: Directory 755
    mode_t m1 = S_IFDIR | S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;
    format_mode_string(m1, buf);
    printf("Expected: drwxr-xr-x, Got: %s\n", buf);
    assert(strcmp(buf, "drwxr-xr-x") == 0);

    // Test 2: File 644
    mode_t m2 = S_IFREG | S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
    format_mode_string(m2, buf);
    printf("Expected: -rw-r--r--, Got: %s\n", buf);
    assert(strcmp(buf, "-rw-r--r--") == 0);

    // Test 3: Sticky directory 1777 (like /tmp)
    mode_t m3 = S_IFDIR | S_ISVTX | S_IRWXU | S_IRWXG | S_IRWXO;
    format_mode_string(m3, buf);
    assert(strcmp(buf, "drwxrwxrwt") == 0);

    // Test 4: setuid with and without the owner execute bit
    format_mode_string(S_IFREG | S_ISUID | S_IRWXU, buf);
    assert(strcmp(buf, "-rws------") == 0);
    format_mode_string(S_IFREG | S_ISUID | S_IRUSR | S_IWUSR, buf);
    assert(strcmp(buf, "-rwS------") == 0);

    // Test 5: setgid and symlink type
    format_mode_string(S_IFREG | S_ISGID | S_IRWXU | S_IXGRP, buf);
    assert(strcmp(buf, "-rwx--s---") == 0);
    format_mode_string(S_IFLNK | S_IRWXU | S_IRWXG | S_IRWXO, buf);
    assert(strcmp(buf, "lrwxrwxrwx") == 0);
}

int main(void)
{
    printf("Running permission tests...\n");
    test_formatting();
    printf("Permission tests passed.\n");
    return 0;
}
