#include "sorting.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// Mock FileInfo creation
static FileInfo *mock_file(const char *name, time_t time)
{
    FileInfo *f = calloc(1, sizeof(FileInfo));
    if (f == NULL) {
        perror("calloc");
        exit(EXIT_FAILURE);
    }
    f->name = strdup(name);
    f->stats.st_mtime = time;
    return f;
}

static void test_name_sort(void)
{
    FileList list;
    list.count = 3;
    list.files = malloc(3 * sizeof(FileInfo *));
    list.files[0] = mock_file("b.txt", 100);
    list.files[1] = mock_file("a.txt", 100);
    list.files[2] = mock_file("C.txt", 100);

    LsOptions opts = {0};
    sort_files(&list, &opts);

    assert(strcasecmp(list.files[0]->name, "a.txt") == 0);
    assert(strcasecmp(list.files[1]->name, "b.txt") == 0);
    assert(strcasecmp(list.files[2]->name, "C.txt") == 0);

    for (int i = 0; i < 3; i++) {
        free(list.files[i]->name);
        free(list.files[i]);
    }
    free(list.files);
}

static void test_time_sort(void)
{
    FileList list;
    list.count = 3;
    list.files = malloc(3 * sizeof(FileInfo *));
    list.files[0] = mock_file("old.txt", 100);
    list.files[1] = mock_file("new.txt", 300);
    list.files[2] = mock_file("mid.txt", 200);

    LsOptions opts = {.time_sort = true};
    sort_files(&list, &opts);

    // Newest first
    assert(strcmp(list.files[0]->name, "new.txt") == 0);
    assert(strcmp(list.files[1]->name, "mid.txt") == 0);
    assert(strcmp(list.files[2]->name, "old.txt") == 0);

    for (int i = 0; i < 3; i++) {
        free(list.files[i]->name);
        free(list.files[i]);
    }
    free(list.files);
}

int main(void)
{
    printf("Running sort tests...\n");
    test_name_sort();
    test_time_sort();
    printf("Sort tests passed.\n");
    return 0;
}
