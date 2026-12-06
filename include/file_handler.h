#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define DOCUMENT_ROOT "./www"

typedef struct {
    char absolute_path[2048];
    const char *mime_type;
    size_t file_size;
    int exists;
    int is_permitted;
} FileInfo;

/**
 * @brief Sanitizes the URI and resolves the file path within the Document Root.
 *
 * @param uri URI received in the request (for example, "/index.html").
 * @param file_info Structure populated with resolved file metadata.
 * @return 0 if the file is safe and exists, or -1 on error.
 */
int resolve_path(const char *uri, FileInfo *file_info);

/**
 * @brief Maps a file extension to the corresponding Content-Type value.
 *
 * @param filepath File path or name.
 * @return The MIME type string (for example, "text/css").
 */
const char *get_mime_type(const char *filepath);

#endif