#ifndef _COMMUNICATION_H_
#define _COMMUNICATION_H_

#define print(x)        write(STDOUT_FILENO, x, strlen(x))
#define print_fd(fd, x) write(fd, x, strlen(x))

int COM_listenCommunication(char *ip, int port);

#endif 