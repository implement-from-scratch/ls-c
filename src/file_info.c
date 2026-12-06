#include "file_info.h"

#include <errno.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void format_mode_string(mode_t mode, char *str)
{
    strcpy(str, "----------");

    // File type
    if (S_ISDIR(mode)) {
        str[0] = 'd';
    } else if (S_ISLNK(mode)) {
        str[0] = 'l';
    } else if (S_ISCHR(mode)) {
        str[0] = 'c';
    } else if (S_ISBLK(mode)) {
        str[0] = 'b';
    } else if (S_ISFIFO(mode)) {
        str[0] = 'p';
    } else if (S_ISSOCK(mode)) {
        str[0] = 's';
    }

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
    // setuid
    if (mode & S_ISUID) {
        str[3] = (mode & S_IXUSR) ? 's' : 'S';
    }

    // Group permissions
    if (mode & S_IRGRP) {
        str[4] = 'r';
    }
    if (mode & S_IWGRP) {
        str[5] = 'w';
    }
    if (mode & S_IXGRP) {
        str[6] = 'x';
    }
    // setgid
    if (mode & S_ISGID) {
        str[6] = (mode & S_IXGRP) ? 's' : 'S';
    }

    // Other permissions
    if (mode & S_IROTH) {
        str[7] = 'r';
    }
    if (mode & S_IWOTH) {
        str[8] = 'w';
    }
    if (mode & S_IXOTH) {
        str[9] = 'x';
    }
    // sticky bit
    if (mode & S_ISVTX) {
        str[9] = (mode & S_IXOTH) ? 't' : 'T';
    }

    // Extended attributes/ACLs usually add a + or @ at end, but we'll stick to basic.
    // For full ls compatibility, the 11th char is usually ' ' or '.' or '+'
    str[10] = '\0';
}

FileInfo *create_file_info(const char *path, const char *name)
{
    // calloc so that stats is all zeros if lstat fails below.
    FileInfo *info = (FileInfo *)calloc(1, sizeof(FileInfo));
    if (!info) {
        return NULL;
    }

    info->name = strdup(name);
    info->path = strdup(path);
    info->owner_name = NULL;
    info->group_name = NULL;
    info->link_target = NULL;
    info->is_hidden = (name[0] == '.');

    if (lstat(path, &info->stats) == -1) {
        // Handle error? For ls, we might just print error and continue,
        // or store that it failed.
        // For now, we just succeed but with zeroed stats to avoid crashing.
        perror(path);
    }

    // Fetch user name
    const struct passwd *passwd_entry = getpwuid(info->stats.st_uid);
    if (passwd_entry) {
        info->owner_name = strdup(passwd_entry->pw_name);
    } else {
        // Fallback to ID string
        char buf[32];
        snprintf(buf, sizeof(buf), "%u", (unsigned int)info->stats.st_uid);
        info->owner_name = strdup(buf);
    }

    // Fetch group name
    const struct group *group_entry = getgrgid(info->stats.st_gid);
    if (group_entry) {
        info->group_name = strdup(group_entry->gr_name);
    } else {
        char buf[32];
        snprintf(buf, sizeof(buf), "%u", (unsigned int)info->stats.st_gid);
        info->group_name = strdup(buf);
    }

    // Handle symlink target
    if (S_ISLNK(info->stats.st_mode)) {
        char link_buf[1024];
        ssize_t len = readlink(path, link_buf, sizeof(link_buf) - 1);
        if (len != -1) {
            link_buf[len] = '\0';
            info->link_target = strdup(link_buf);
        }
    }

    format_mode_string(info->stats.st_mode, info->permission_str);

    return info;
}

void free_file_info(FileInfo *info)
{
    if (!info) {
        return;
    }
    free((void *)info->name);
    free((void *)info->path);
    free((void *)info->owner_name);
    free((void *)info->group_name);
    if (info->link_target) {
        free((void *)info->link_target);
    }
    free((void *)info);
}
