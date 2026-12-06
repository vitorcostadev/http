#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H

#include "file_handler.h"
#include "http_parser.h"

/**
 * @brief Sends a static file to the client socket (HTTP status 200 OK).
 *
 * @param client_fd Socket descriptor for the client.
 * @param file_info Structure containing the opened file and its metadata.
 */
void send_file(int client_fd, const FileInfo *file_info);

/**
 * @brief Sends a confirmation response for a POST request.
 *
 * @param client_fd Socket descriptor for the client.
 * @param json_response JSON string containing the response data.
 */
void send_post_success(int client_fd, const char *json_response);

/**
 * @brief Sends a standardized HTTP error response.
 *
 * Supported statuses include 400, 403, 404, 405, 411, 413, and 505.
 *
 * @param client_fd Socket descriptor for the client.
 * @param status_code Numeric HTTP error status code.
 */
void send_error(int client_fd, int status_code);
#endif