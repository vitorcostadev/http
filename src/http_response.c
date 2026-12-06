#include "http_response.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

static int send_all(int client_fd, const void *data, size_t length)
{
    const char *bytes = data;
    size_t total_sent = 0;
    int flags = 0;

#ifdef MSG_NOSIGNAL
    flags |= MSG_NOSIGNAL;
#endif

    while (total_sent < length) {
        ssize_t sent = send(
            client_fd,
            bytes + total_sent,
            length - total_sent,
            flags
        );
        if (sent < 0 && errno == EINTR) {
            continue;
        }
        if (sent <= 0) {
            return -1;
        }
        total_sent += (size_t)sent;
    }

    return 0;
}

static int send_file_response(
    int client_fd,
    const FileInfo *file_info,
    int status_code,
    const char *status_message
)
{
    if (file_info == NULL) {
        return -1;
    }

    FILE *file = fopen(file_info->absolute_path, "rb");
    if (file == NULL) {
        return -1;
    }

    const char *mime_type = file_info->mime_type != NULL
        ? file_info->mime_type
        : "application/octet-stream";
    char header[1024];
    int header_len = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n",
        status_code,
        status_message,
        mime_type,
        file_info->file_size
    );

    if (header_len < 0 || (size_t)header_len >= sizeof(header)) {
        fprintf(stderr, "Failed to format HTTP response headers.\n");
        fclose(file);
        return 1;
    }

    if (send_all(client_fd, header, (size_t)header_len) != 0) {
        perror("send");
        fclose(file);
        return 1;
    }

    char buffer[4096];
    size_t remaining = file_info->file_size;
    while (remaining > 0) {
        size_t bytes_to_read = remaining < sizeof(buffer)
            ? remaining
            : sizeof(buffer);
        size_t bytes_read = fread(buffer, 1, bytes_to_read, file);
        if (bytes_read == 0) {
            if (ferror(file)) {
                perror("fread");
            } else {
                fprintf(stderr, "File ended before its reported size.\n");
            }
            fclose(file);
            return 1;
        }

        if (send_all(client_fd, buffer, bytes_read) != 0) {
            perror("send");
            fclose(file);
            return 1;
        }
        remaining -= bytes_read;
    }

    if (fclose(file) != 0) {
        perror("fclose");
    }
    return 1;
}

void send_error(int client_fd, int status_code)
{
    const char *status_message = "Error";
    const char *body_text = "Error processing the request.";

    switch (status_code) {
    case 400:
        status_message = "Bad Request";
        body_text = "Malformed HTTP request.";
        break;
    case 403:
        status_message = "Forbidden";
        body_text = "Access to the requested resource is denied.";
        break;
    case 404:
        status_message = "Not Found";
        body_text = "The requested resource was not found on this server.";
        break;
    case 405:
        status_message = "Method Not Allowed";
        body_text = "The HTTP method is not allowed.";
        break;
    case 411:
        status_message = "Length Required";
        body_text = "The Content-Length header is required for POST requests.";
        break;
    case 413:
        status_message = "Payload Too Large";
        body_text = "The request body exceeds the maximum size limit (2 MB).";
        break;
    case 500:
        status_message = "Internal Server Error";
        body_text = "An internal server error occurred while processing the request.";
        break;
    case 505:
        status_message = "HTTP Version Not Supported";
        body_text = "The HTTP protocol version is not supported.";
        break;
    default:
        break;
    }

    if (status_code == 404) {
        FileInfo custom_404;
        if (resolve_path("/404.html", &custom_404) == 0
            && custom_404.exists
            && send_file_response(
                client_fd,
                &custom_404,
                status_code,
                status_message
            ) >= 0) {
            return;
        }
    }

    char body[2048];
    int body_len = snprintf(
        body,
        sizeof(body),
        "<h1>%d %s</h1><p>%s</p>",
        status_code,
        status_message,
        body_text
    );
    if (body_len < 0 || (size_t)body_len >= sizeof(body)) {
        fprintf(stderr, "Failed to format HTTP error response body.\n");
        return;
    }

    char header[1024];
    int header_len = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: text/html; charset=utf-8\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n",
        status_code,
        status_message,
        body_len
    );
    if (header_len < 0 || (size_t)header_len >= sizeof(header)) {
        fprintf(stderr, "Failed to format HTTP error response headers.\n");
        return;
    }

    if (send_all(client_fd, header, (size_t)header_len) != 0
        || send_all(client_fd, body, (size_t)body_len) != 0) {
        perror("send");
    }
}

void send_file(int client_fd, const FileInfo *file_info)
{
    if (send_file_response(client_fd, file_info, 200, "OK") < 0) {
        send_error(client_fd, 404);
    }
}

void send_post_success(int client_fd, const char *json_response)
{
    if (json_response == NULL) {
        fprintf(stderr, "Cannot send a POST response with a null body.\n");
        return;
    }

    size_t body_len = strlen(json_response);
    char header[512];
    int header_len = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json; charset=utf-8\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n",
        body_len
    );
    if (header_len < 0 || (size_t)header_len >= sizeof(header)) {
        fprintf(stderr, "Failed to format POST response headers.\n");
        return;
    }

    if (send_all(client_fd, header, (size_t)header_len) != 0
        || send_all(client_fd, json_response, body_len) != 0) {
        perror("send");
    }
}
