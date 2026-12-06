#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "file_handler.h"
#include "http_parser.h"
#include "http_response.h"
#include "socket_server.h"

#define PORT 8080
#define BACKLOG 128
#define BUFFER_SIZE MAX_HEADER_SIZE

static int has_complete_headers(const char *buffer, size_t length)
{
    for (size_t i = 0; i + 3 < length; i++) {
        if (buffer[i] == '\r' && buffer[i + 1] == '\n'
            && buffer[i + 2] == '\r' && buffer[i + 3] == '\n') {
            return 1;
        }
    }

    return 0;
}

int main(void)
{
    int server_fd = socket_server_init(PORT, BACKLOG);
    if (server_fd < 0) {
        return EXIT_FAILURE;
    }

    for (;;) {
        struct sockaddr_in client_addr;
        int client_fd = socket_server_accept(server_fd, &client_addr);
        if (client_fd < 0) {
            continue;
        }

        char buffer[BUFFER_SIZE];
        size_t bytes_read = 0;
        int headers_complete = 0;

        while (bytes_read < sizeof(buffer) - 1 && !headers_complete) {
            ssize_t received = recv(
                client_fd,
                buffer + bytes_read,
                sizeof(buffer) - 1 - bytes_read,
                0
            );
            if (received < 0 && errno == EINTR) {
                continue;
            }
            if (received <= 0) {
                if (received < 0) {
                    perror("recv");
                }
                break;
            }

            bytes_read += (size_t)received;
            headers_complete = has_complete_headers(buffer, bytes_read);
        }
        buffer[bytes_read] = '\0';

        if (!headers_complete) {
            send_error(client_fd, 400);
        } else {
            HttpRequest request;
            int body_offset = parse_request(buffer, bytes_read, &request);

            if (body_offset < 0) {
                send_error(
                    client_fd,
                    request.error_status != 0 ? request.error_status : 400
                );
            } else if (request.method == GET) {
                FileInfo file_info;
                if (resolve_path(request.uri, &file_info) == 0
                    && file_info.exists) {
                    send_file(client_fd, &file_info);
                } else if (!file_info.is_permitted) {
                    send_error(client_fd, 403);
                } else {
                    send_error(client_fd, 404);
                }
            } else if (request.method == POST) {
                HttpPostRequest post_request = {0};
                post_request.request = request;

                int post_status = read_post_body(
                    client_fd,
                    &post_request,
                    buffer,
                    bytes_read,
                    body_offset
                );

                if (post_status == 200) {
                    printf("[POST received]: %s\n", post_request.body);
                    const char *json_ack =
                        "{\"status\":\"success\","
                        "\"message\":\"Payload processed!\"}";
                    send_post_success(client_fd, json_ack);
                } else {
                    send_error(
                        client_fd,
                        post_status > 0 ? post_status : 400
                    );
                }

                free(post_request.body);
            }
        }

        if (close(client_fd) != 0) {
            perror("close");
        }
    }

    close(server_fd);
    return EXIT_SUCCESS;
}
