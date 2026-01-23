#include "sorting.h"

#include <stdlib.h>
#include <string.h>
#include <strings.h> // strcasecmp

// Global pointer to options for use in qsort comparator context
// (Since qsort doesn't pass a context pointer in standard C)
static const LsOptions *g_options = NULL;

static int compare_name(const void *a, const void *b)
{
    const FileInfo *fa = *(const FileInfo **)a;
    const FileInfo *fb = *(const FileInfo **)b;
    // Use strcasecmp for user friendliness, or strcmp for strict posix
    return strcasecmp(fa->name, fb->name);
}

static int compare_time(const void *a, const void *b)
{
    const FileInfo *fa = *(const FileInfo **)a;
    const FileInfo *fb = *(const FileInfo **)b;

    // Newer time first -> descending order
    if (fb->stats.st_mtime > fa->stats.st_mtime)
        return 1;
    if (fb->stats.st_mtime < fa->stats.st_mtime)
        return -1;

// Nanosecond precision if available (Linux/Mac specific macros)
#ifdef __APPLE__
    if (fb->stats.st_mtimespec.tv_nsec > fa->stats.st_mtimespec.tv_nsec)
        return 1;
    if (fb->stats.st_mtimespec.tv_nsec < fa->stats.st_mtimespec.tv_nsec)
        return -1;
#elif defined(_POSIX_C_SOURCE) && _POSIX_C_SOURCE >= 200809L
    if (fb->stats.st_mtim.tv_nsec > fa->stats.st_mtim.tv_nsec)
        return 1;
    if (fb->stats.st_mtim.tv_nsec < fa->stats.st_mtim.tv_nsec)
        return -1;
#endif

    // Fallback to name if times are identical
    return compare_name(a, b);
}

static int compare_wrapper(const void *a, const void *b)
{
    int result = 0;
    if (g_options->time_sort) {
        result = compare_time(a, b);
    } else {
        result = compare_name(a, b);
    }

    if (g_options->reverse_sort) {
        return -result;
    }
    return result;
}

void sort_files(FileList *list, const LsOptions *options)
{
    if (!list || list->count < 2)
        return;

    // Set global context for qsort
    // Note: Not thread safe, but acceptable for this CLI tool
    g_options = options;

    qsort(list->files, list->count, sizeof(FileInfo *), compare_wrapper);

    g_options = NULL;
}
