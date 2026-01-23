#include "dir_ops.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void add_file_to_list(FileList *list, FileInfo *info)
{
    if (list->count >= list->capacity) {
        size_t new_cap = list->capacity == 0 ? 16 : list->capacity * 2;
        // Explicitly cast the pointer to realloc to void* to avoid implicit cast warnings,
        // and explicit cast return value.
        void *new_ptr = realloc((void *)list->files, new_cap * sizeof(FileInfo *));
        if (!new_ptr) {
            return;
        }
        list->files = (FileInfo **)new_ptr;
        list->capacity = new_cap;
    }
    list->files[list->count++] = info;
}

static void process_directory_entry(const char *path, const struct dirent *entry, FileList *list)
{
    // Construct full path for lstat
    // Be careful with buffer sizes.
    size_t path_len = strlen(path);
    size_t name_len = strlen(entry->d_name);
    char *full_path = (char *)malloc(path_len + name_len + 2);

    if (full_path) {
        // Handle trailing slash in path if user provided "dir/"
        if (path[path_len - 1] == '/') {
            sprintf(full_path, "%s%s", path, entry->d_name);
        } else {
            sprintf(full_path, "%s/%s", path, entry->d_name);
        }

        FileInfo *info = create_file_info(full_path, entry->d_name);
        if (info) {
            add_file_to_list(list, info);
        }
        free((void *)full_path);
    }
}

FileList *read_directory(const char *path, bool show_hidden)
{
    struct dirent **namelist = NULL;
    // scandir is generally preferred over readdir for thread safety considerations
    // as it allocates the list. Using default alphasort or NULL (no sort)
    // depending on requirements. ls-c sorts later, so NULL is fine.
    // However, scandir returning a list simplifies memory management of dirents.
    int entry_count = scandir(path, &namelist, NULL, NULL);
    if (entry_count < 0) {
        perror(path);
        return NULL;
    }

    FileList *list = (FileList *)calloc(1, sizeof(FileList));
    if (!list) {
        // Free namelist if allocation fails
        for (int i = 0; i < entry_count; i++) {
            free((void *)namelist[i]);
        }
        free((void *)namelist);
        return NULL;
    }

    // Optimization: Pre-allocate list capacity
    if (entry_count > 0) {
        list->files = (FileInfo **)malloc((size_t)entry_count * sizeof(FileInfo *));
        if (list->files) {
            list->capacity = (size_t)entry_count;
        }
    }

    for (int i = 0; i < entry_count; i++) {
        struct dirent *entry = namelist[i];

        // Skip hidden files if not requested
        if (!show_hidden && entry->d_name[0] == '.') {
            free((void *)entry);
            continue;
        }

        process_directory_entry(path, entry, list);
        free((void *)entry);
    }
    free((void *)namelist);

    return list;
}

void free_file_list(FileList *list)
{
    if (!list) {
        return;
    }
    for (size_t i = 0; i < list->count; i++) {
        free_file_info(list->files[i]);
    }
    free((void *)list->files);
    free((void *)list);
}
