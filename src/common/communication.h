#ifndef _COMMUNICATION_H_
#define _COMMUNICATION_H_

#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <errno.h>

#define print(x)        write(STDOUT_FILENO, x, strlen(x))
#define print_fd(fd, x) write(fd, x, strlen(x))

int COM_openListenConn(char *ip, int port, int valor_max_connexions);

#endif 