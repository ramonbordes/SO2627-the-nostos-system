#include "utils.h"

#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>


///TODO: mirar si esta be del tot em dou de tmb posar le fd


int UTILS_crear_socket_servidor(int port) {
    int sockfd;
    int opt = 1;
    struct sockaddr_in server_addr;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        print("Error creating socket\n");
        return -1;
    }

    ///TODO: quan es desconecta un odiseus i despres es torna a conectar que retori tot com abans

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        print("Error binding socket\n");
        close(sockfd);
        return -1;
    }

    if (listen(sockfd, 5) < 0) {
        print("Error listening on socket\n");
        close(sockfd);
        return -1;
    }

    return sockfd;
}