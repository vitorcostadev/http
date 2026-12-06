#define _POSIX_C_SOURCE 200809L

#include "http_parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

int parse_request(
    const char *buffer,
    size_t bytes_read,
    HttpRequest *req
){
    memset(req, 0, sizeof(HttpRequest));
    req->is_valid = 0;

    if (buffer == NULL || req == NULL) {
        if (req != NULL) {
            req->error_status = 400;
        }
        return -1;
    }

    size_t header_len = 0;
    for (size_t i = 0; i + 3 < bytes_read; i++) {
        if (buffer[i] == '\r' && buffer[i + 1] == '\n'
            && buffer[i + 2] == '\r' && buffer[i + 3] == '\n') {
            header_len = i + 4;
            break;
        }
    }

    if (header_len == 0) {
        req->error_status = 400;
        return -1;
    }

    char *header_tmp = malloc(header_len + 1);
    if (header_tmp == NULL) {
        req->error_status = 500;
        return -1;
    }

    memcpy(header_tmp, buffer, header_len);
    header_tmp[header_len] = '\0';

    char *saveptr = NULL;
    char *line = strtok_r(header_tmp, "\r\n", &saveptr);
    if (line == NULL) {
        free(header_tmp);
        req->error_status = 400;
        return -1;
    }

    char method_str[16] = {0};
    char uri_str[512] = {0};
    char version_str[16] = {0};

    int tokens = sscanf(
        line,
        "%15s %511s %15s",
        method_str,
        uri_str,
        version_str
    );

    if (tokens != 3) {
        free(header_tmp);
        req->error_status = 400;
        return -1;
    }

    if (strcmp(method_str, "GET") == 0) {
        req->method = GET;
    } else if (strcmp(method_str, "POST") == 0) {
        req->method = POST;
    } else if (strcmp(method_str, "PUT") == 0
               || strcmp(method_str, "DELETE") == 0
               || strcmp(method_str, "HEAD") == 0
               || strcmp(method_str, "OPTIONS") == 0) {
        req->method = UNSUPPORTED;
        free(header_tmp);
        req->error_status = 405;
        return -1;
    } else {
        req->method = UNKNOWN;
        free(header_tmp);
        req->error_status = 400;
        return -1;
    }

    if(
        strcmp(version_str, "HTTP/1.1") != 0
        && strcmp(version_str, "HTTP/1.0") != 0
    ){
        free(header_tmp);
        req->error_status = 505;
        return -1;
    }

    memcpy(req->raw_method, method_str, sizeof(req->raw_method));
    strncpy(req->uri, uri_str, sizeof(req->uri) - 1);
    memcpy(req->version, version_str, sizeof(req->version));

    int has_host = 0;
    char *header_line = strtok_r(NULL, "\r\n", &saveptr);
    while (header_line != NULL){
        if(strncasecmp(header_line, "Host:", 5) == 0){
            char *val = header_line + 5;
            while(*val == ' ') val++;
            strncpy(req->host, val, sizeof(req->host) - 1);
            has_host = 1;
        }else if(strncasecmp(header_line, "Content-Type:", 13) == 0){
            char *val = header_line + 13;
            while (*val == ' ' || *val == ':') val++;
            strncpy(req->content_type, val, sizeof(req->content_type) - 1);
        }else if(strncasecmp(header_line, "Content-Length:", 15) == 0){
            char *val = header_line + 15;
            while (*val == ' ' || *val == ':') val++;
            req->content_length = (size_t)strtoull(val, NULL, 10);
        }
        header_line = strtok_r(NULL, "\r\n", &saveptr);
    }

    free(header_tmp);

    if(strcmp(version_str, "HTTP/1.1") == 0 && !has_host){
        req->error_status = 400;
        return -1;
    }

    req->is_valid = 1;
    req->error_status = 0;
    return (int)header_len;
}

int read_post_body(
    int client_fd,
    HttpPostRequest *post_req,
    const char *initial_buffer,
    size_t initial_len,
    int body_offset
) {
    if (post_req == NULL) {
        return 500;
    }

    post_req->body = NULL;
    post_req->body_len = 0;

    size_t content_len = post_req->request.content_length;
    if (content_len == 0) {
        return 411;
    }
    if (content_len > MAX_PAYLOAD_SIZE) {
        return 413;
    }

    post_req->body = malloc(content_len + 1);
    if (post_req->body == NULL) {
        return 500;
    }

    size_t bytes_already_read = 0;
    if (body_offset >= 0
        && (size_t)body_offset < initial_len
        && initial_buffer != NULL) {
        bytes_already_read = initial_len - (size_t)body_offset;
        if (bytes_already_read > content_len) {
            bytes_already_read = content_len;
        }
        memcpy(post_req->body,
               initial_buffer + body_offset,
               bytes_already_read);
    }

    size_t total_read = bytes_already_read;
    while (total_read < content_len) {
        ssize_t bytes = recv(client_fd,
                             post_req->body + total_read,
                             content_len - total_read,
                             0);
        if (bytes < 0) {
            free(post_req->body);
            post_req->body = NULL;
            return 500;
        }
        if (bytes == 0) {
            free(post_req->body);
            post_req->body = NULL;
            return -1;
        }
        total_read += (size_t)bytes;
    }

    post_req->body[content_len] = '\0';
    post_req->body_len = content_len;
    return 200;
}

void free_post_request(HttpPostRequest *post_req){
    if(post_req && post_req->body){
        free(post_req->body);
        post_req->body = NULL;
        post_req->body_len = 0;
    }
}