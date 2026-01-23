#ifndef FILESYSTEM_FILE_INFO_H
#define FILESYSTEM_FILE_INFO_H

#include <stdbool.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

/**
 * structure holding all necessary metadata for a file.
 * We cache this information to avoid repeated stat calls and
 * to facilitate sorting.
 */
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

/**
 * Initialize a FileInfo structure for a given path/name.
 * Performs lstat and populates fields.
 */
FileInfo *create_file_info(const char *path, const char *name);

/**
 * Free memory associated with a FileInfo structure.
 */
void free_file_info(FileInfo *info);

/**
 * Fill the permission_str buffer based on st_mode.
 */
void format_mode_string(mode_t mode, char *output);

#endif // FILESYSTEM_FILE_INFO_H
