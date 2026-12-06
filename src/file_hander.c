#define _XOPEN_SOURCE 700

#include "file_handler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

const char *get_mime_type(const char *filepath)
{
    if (filepath == NULL) {
        return "application/octet-stream";
    }

    const char *extension = strrchr(filepath, '.');
    const char *separator = strrchr(filepath, '/');
    if (extension == NULL || (separator != NULL && extension < separator)) {
        return "application/octet-stream";
    }

    if (strcmp(extension, ".html") == 0 || strcmp(extension, ".htm") == 0) {
        return "text/html; charset=utf-8";
    }
    if (strcmp(extension, ".css") == 0) {
        return "text/css";
    }
    if (strcmp(extension, ".js") == 0) {
        return "application/javascript";
    }
    if (strcmp(extension, ".json") == 0) {
        return "application/json";
    }
    if (strcmp(extension, ".png") == 0) {
        return "image/png";
    }
    if (strcmp(extension, ".jpg") == 0 || strcmp(extension, ".jpeg") == 0) {
        return "image/jpeg";
    }
    if (strcmp(extension, ".gif") == 0) {
        return "image/gif";
    }
    if (strcmp(extension, ".svg") == 0) {
        return "image/svg+xml";
    }
    if (strcmp(extension, ".ico") == 0) {
        return "image/x-icon";
    }
    if (strcmp(extension, ".txt") == 0) {
        return "text/plain; charset=utf-8";
    }

    return "application/octet-stream";
}

static int has_parent_directory_segment(const char *path)
{
    const char *segment = path;

    while (*segment != '\0') {
        while (*segment == '/') {
            segment++;
        }

        const char *segment_end = segment;
        while (*segment_end != '\0' && *segment_end != '/') {
            segment_end++;
        }

        if (segment_end - segment == 2
            && segment[0] == '.' && segment[1] == '.') {
            return 1;
        }

        segment = segment_end;
    }

    return 0;
}

static int path_is_within_root(const char *path, const char *root)
{
    size_t root_len = strlen(root);

    if (strncmp(path, root, root_len) != 0) {
        return 0;
    }
    if (root_len == 1 && root[0] == '/') {
        return 1;
    }

    return path[root_len] == '\0' || path[root_len] == '/';
}

int resolve_path(const char *uri, FileInfo *file_info)
{
    if (file_info == NULL) {
        return -1;
    }

    memset(file_info, 0, sizeof(*file_info));
    if (uri == NULL || uri[0] != '/' || has_parent_directory_segment(uri)) {
        return -1;
    }
    file_info->is_permitted = 1;

    const char *target_uri = strcmp(uri, "/") == 0 ? "/index.html" : uri;
    int path_len = snprintf(
        file_info->absolute_path,
        sizeof(file_info->absolute_path),
        "%s%s",
        DOCUMENT_ROOT,
        target_uri
    );
    if (path_len < 0 || (size_t)path_len >= sizeof(file_info->absolute_path)) {
        file_info->absolute_path[0] = '\0';
        return -1;
    }

    char *root_path = realpath(DOCUMENT_ROOT, NULL);
    char *resolved_path = realpath(file_info->absolute_path, NULL);
    if (root_path == NULL || resolved_path == NULL) {
        free(root_path);
        free(resolved_path);
        file_info->absolute_path[0] = '\0';
        return -1;
    }

    if (!path_is_within_root(resolved_path, root_path)
        || strlen(resolved_path) >= sizeof(file_info->absolute_path)) {
        free(root_path);
        free(resolved_path);
        file_info->absolute_path[0] = '\0';
        return -1;
    }

    struct stat file_stat;
    if (stat(resolved_path, &file_stat) != 0 || !S_ISREG(file_stat.st_mode)) {
        free(root_path);
        free(resolved_path);
        file_info->absolute_path[0] = '\0';
        return -1;
    }

    size_t resolved_len = strlen(resolved_path);
    memcpy(file_info->absolute_path, resolved_path, resolved_len + 1);
    file_info->mime_type = get_mime_type(file_info->absolute_path);
    file_info->file_size = (size_t)file_stat.st_size;
    file_info->exists = 1;
    file_info->is_permitted = 1;

    free(root_path);
    free(resolved_path);
    return 0;
}
