#include "communication.h"

#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "../common/utils.h"

#define ERR_CODE_SOCKET -1
#define ERR_ARGS "ERROR: The number of arguments is not 2."
#define ERR_SOCKET "ERROR: Could not create socket\n"
#define ERR_CONV_IP "ERROR: Could not convert IP address\n"
#define ERR_BIND "ERROR: Could not bind to port\n"
#define ERR_ACCEPT "ERROR accepting connection\n"

///TODO: mirar si esta be del tot em dou de tmb posar le fd




int COM_openListenConn(char *ip, int port, int valor_max_connexions) {
    struct sockaddr_in s_addr;
    int fd_socket = -1;

    fd_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (fd_socket < 0) {
        print(ERR_SOCKET);
        return ERR_CODE_SOCKET;
    }

    memset(&s_addr, 0, sizeof(s_addr));
    s_addr.sin_family = AF_INET;
    s_addr.sin_port = htons(port);

    // s_addr.sin_addr.s_addr = INADDR_ANY;
    
    if (inet_pton(AF_INET, ip, &s_addr.sin_addr) < 0) {
        print(ERR_CONV_IP);
        close(fd_socket);
        return ERR_CODE_SOCKET;
    }

    if (bind(fd_socket, (void *) &s_addr, sizeof(s_addr)) < 0) {
        print(ERR_BIND);
        close(fd_socket);
        return ERR_CODE_SOCKET;
    }

    listen(fd_socket, valor_max_connexions);

    return fd_socket;
}
