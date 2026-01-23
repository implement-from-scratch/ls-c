#include "dir_ops.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void add_file_to_list(FileList *list, FileInfo *info)
{
    if (list->count >= list->capacity) {
        size_t new_cap = list->capacity == 0 ? 16 : list->capacity * 2;
        FileInfo **new_files = (FileInfo **)realloc(list->files, new_cap * sizeof(FileInfo *));
        if (!new_files) {
            return;
        }
        list->files = new_files;
        list->capacity = new_cap;
    }
    list->files[list->count++] = info;
}

FileList *read_directory(const char *path, bool show_hidden)
{
    DIR *dir = opendir(path);
    if (!dir) {
        perror(path);
        return NULL;
    }

    FileList *list = (FileList *)calloc(1, sizeof(FileList));
    const struct dirent *entry = NULL;

    while ((entry = readdir(dir)) != NULL) {
        if (!show_hidden && entry->d_name[0] == '.') {
            continue;
        }

        // Construct full path for lstat
        // Be careful with buffer sizes.
        size_t path_len = strlen(path);
        size_t name_len = strlen(entry->d_name);
        char *full_path = malloc(path_len + name_len + 2);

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
        free(full_path);
    }

    closedir(dir);
    return list;
}

void free_file_list(FileList *list)
{
    if (!list)
        return;
    for (size_t i = 0; i < list->count; i++) {
        free_file_info(list->files[i]);
    }
    free((void *)list->files);
    free((void *)list);
}
