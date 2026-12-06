#include "file_info.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

// The tests are run from the project root, so the Makefile always exists.
static void test_regular_file(void)
{
    FileInfo *info = create_file_info("Makefile", "Makefile");
    assert(info != NULL);
    assert(info->is_hidden == false);
    assert(S_ISREG(info->stats.st_mode));
    assert(info->stats.st_size > 0);
    assert(strcmp(info->name, "Makefile") == 0);
    assert(info->owner_name != NULL);
    assert(info->group_name != NULL);
    assert(info->link_target == NULL);
    assert(info->permission_str[0] == '-');
    free_file_info(info);
}

static void test_directory(void)
{
    FileInfo *info = create_file_info("src", "src");
    assert(info != NULL);
    assert(S_ISDIR(info->stats.st_mode));
    assert(info->permission_str[0] == 'd');
    free_file_info(info);
}

static void test_hidden_name(void)
{
    FileInfo *info = create_file_info(".", ".");
    assert(info != NULL);
    assert(info->is_hidden == true);
    free_file_info(info);
}

static void test_missing_file(void)
{
    // A missing file still returns a FileInfo, with zeroed stats.
    FileInfo *info = create_file_info("does-not-exist", "does-not-exist");
    assert(info != NULL);
    assert(info->stats.st_size == 0);
    assert(info->stats.st_mode == 0);
    free_file_info(info);
}

int main(void)
{
    printf("Running basic tests...\n");
    test_regular_file();
    test_directory();
    test_hidden_name();
    test_missing_file();
    printf("Basic tests passed.\n");
    return 0;
}
