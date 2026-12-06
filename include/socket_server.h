#ifndef SOCKET_SERVER_H
#define SOCKET_SERVER_H

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

/**
 * @brief Initialize the server socket TCP, realize the bind in the door and 
 * enter in listening mode.
 * 
 * @param port TCP port (eg. 8080)
 * @param backlog Max num of pendent connections in the queue (eg. 128)
 * @return int file descriptor of server socket (server_fd) in success, or end in a fail.
 */
int socket_server_init(int port, int backlog);

/**
 * @brief Wait and accept a new TCP connection from a client.
 * 
 * @param server_fd File descriptor of server socket.
 * @param client_addr Pointer to store a client connection (client_fd) or -1 in error case.
 */
int socket_server_accept(int server_fd, struct sockaddr_in *client_addr);

/**
 * @brief End a socket safely.
 * 
 * @param fd File descriptor of socket to be closed.
 */
void socket_server_close(int fd);

#endif