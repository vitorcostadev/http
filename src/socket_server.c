#include "socket_server.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

static void on_error(const char *message, int *server_fd)
{
    perror(message);
    if (server_fd != NULL && *server_fd >= 0) {
        close(*server_fd);
        *server_fd = -1;
    }
    exit(EXIT_FAILURE);
}

int socket_server_init(int port, int backlog){
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if(server_fd < 0){
        perror("[socket server] : Error in socket creation.");
        exit(EXIT_FAILURE);
    }

    if(
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))
        < 0
    ){
        on_error("[socket server] : Error in setsocketopt(SO_REUSEADDR)", &server_fd);
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if(
        bind(server_fd, (struct sockaddr *) &address, sizeof(address))
        < 0
    ){
        on_error("[socket server] : Error in bind (port in use / no permission)", &server_fd);
    }

    if(listen(server_fd, backlog) < 0){
        on_error("[socket server] : Error on listen.", &server_fd);
    }

    printf("[socket server] : TCP Server initalized and listeining on port %d\n", port);
    return server_fd;
}

int socket_server_accept(int server_fd, struct sockaddr_in *client_addr){
    socklen_t addr_len = sizeof(struct sockaddr_in);
    int client_fd = accept(server_fd, (struct sockaddr *)client_addr, &addr_len);

    if(client_fd < 0){
        perror("[socket server] Warning : Failed to accept the client connection");
        return -1;
    }

    return client_fd;
}

void socket_server_close(int fd){
    if(fd >= 0) close(fd);
    perror("[socket server] : Invalid file descriptor.");
    exit(EXIT_FAILURE);
}