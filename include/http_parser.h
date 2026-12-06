#ifndef HTTP_PARSER_H 
#define HTTP_PARSER_H

#include <stddef.h>

#define MAX_HEADER_SIZE 8192
#define MAX_PAYLOAD_SIZE (2 * 1024 * 1024)

typedef enum{
    GET,
    POST,
    UNSUPPORTED,
    UNKNOWN
} HttpMethod;

typedef struct {
    HttpMethod method;
    char raw_method[16];
    char uri[1024];
    char version[16];
    char host[256];
    char content_type[128];
    size_t content_length;
    int is_valid;
    int error_status;
} HttpRequest;

typedef struct{
    HttpRequest request;
    char *body;
    size_t body_len;
} HttpPostRequest;

/**
 * @brief Realize the parsing of Request Line and HTTP headers.
 * 
 * @param buffer Pointer to readed socket buffer.
 * @param bytes_total Total of readed bytes in buffer.
 * @param req Destination structure to store the extracted data.
 * @return int Offset in bytes where the body starts (pos rnrn), or -1 error case.
 */
int parse_request(const char *buffer, size_t bytes_read, HttpRequest *req);

/**
 * @brief Reads the complete POST request body from the TCP socket.
 *
 * @param client_fd Socket descriptor for the client.
 * @param post_req Structure containing the headers and allocated body buffer.
 * @param initial_buffer Buffer from the initial socket read.
 * @param initial_len Number of bytes read during the initial read.
 * @param body_offset Initial position of the body in the original buffer.
 * @return HTTP status code (200 on success, or 411, 413, or 500 on failure).
 */
int read_post_body(
    int client_fd, 
    HttpPostRequest *post_req, 
    const char *initial_buffer, 
    size_t initial_len, 
    int body_offset
);
#endif