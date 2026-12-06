/***********************************************
*
* @Purpose: Implementació del modul Communication per fer comunicacions per sockets seguint el protocol
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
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

#include "communication.h"
#include "utils.h"

#define ERR_CODE_SOCKET -1
#define ERR_ARGS "ERROR: The number of arguments is not 2."
#define ERR_SOCKET "ERROR: Could not create socket\n"
#define ERR_CONV_IP "ERROR: Could not convert IP address\n"
#define ERR_BIND "ERROR: Could not bind to port\n"
#define ERR_ACCEPT "ERROR accepting connection\n"

/**
 * Obre una connexió TCP a una @IP i un PORT on espera connexions un servidor
 * @param ip    string contenint una @ IPv4
 * @param port  # port on el servidor espera la connexio
 * @return file descriptor del socket connectat o `-1` en cas d'error
 */
int COMM_clientConnectSocket(char *ip, int port) {
    struct sockaddr_in address;


    // Set struct sockaddr_in
    memset(&address, 0, sizeof(struct sockaddr_in));
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &(address.sin_addr)) <= 0) return -1;

    // Obrir socket (file descriptor)
    int sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sockfd < 0) return -1;

    // connect
    if (connect(sockfd, (const struct sockaddr *)&address, sizeof(address)) != 0) {
        close(sockfd);
        return -1;
    }
    // connect() == 0 OK
    return sockfd;
}
/**
 * Envia un frame de comunicació pel file descriptor especificat.
 * @param fd FD al que es vol enviar el frame
 * @param type byte que indica el tipus de frame
 * @param flags byte que conte els valors dels possibles flags del frame
 * @param data_len longitud de les dades a enviar
 * @param data punter a les dades a enviar
 * @return bytes escrits al FD amb èxit. `-1` en cas d'error
 */
int COMM_sendFrame(int fd, uint8_t type, uint8_t flags, int data_len, const void *data) {
    if (fd < 0) return -1;
    if (data_len > COMM_DATA_LEN) data_len = COMM_DATA_LEN;
    if (data == NULL) data_len = 0;  

    uint8_t serial[COMM_FRAME_LEN];
    memset(serial, 0, COMM_FRAME_LEN);

    serial[0] = type;
    serial[1] = flags;
    serial[2] = (uint8_t)data_len;

    uint8_t *buffer = (uint8_t *)data;
    for (int i = 0; i < data_len; i++) serial[i + COMM_HEADER_LEN] = buffer[i];

    int bytes = write(fd, serial, COMM_FRAME_LEN);
    return (bytes == COMM_FRAME_LEN) ? bytes : -1;
}
/**
 * Llegeix un frame de comunicació del file descriptor especificat.
 * @param fd FD del que es vol llegir el frame
 * @param msg punter a un struct `COMM_Message` on guarda les dades rebudes
 * @return bytes llegits correctament del FD, `0` si s'ha llegit bé i l'altre extrem ha tancat el FD, `-1` en cas d'error en el `read()`
 */
int COMM_recvFrame(int fd, COMM_Message *msg) {
    if (fd < 0 || msg == NULL) return -1;

    uint8_t serial[COMM_FRAME_LEN];
    memset(serial, 0, COMM_FRAME_LEN);

    int bytes = read(fd, serial, COMM_FRAME_LEN);
    if (bytes <= 0) return bytes;

    memset(msg, 0, sizeof(COMM_Message));
    msg->type = serial[0];
    msg->flags = serial[1];
    msg->data_len = (int)serial[2];

    if (msg->data_len > COMM_DATA_LEN) msg->data_len = COMM_DATA_LEN;
    memcpy(msg->data, serial + COMM_HEADER_LEN, msg->data_len);
    msg->data[msg->data_len] = '\0';

    return bytes;
}

/**
 * Serialitza i Envia un missatge pel File Descriptor especificat
 * @param fd FD al que es vol enviar el missatge
 * @param type byte que indica el tipus de missatge
 * @param flags byte que conte els valors dels possibles flags del missatge
 * @param data cadena de caràcters que conté les dades del missatge de llargada menor o igual a `253` chars
 * @return bytes escrits al FD amb èxit. `-1` en cas d'error
 */
int COMM_sendMessage(int fd, uint8_t type, uint8_t flags, char *data) {
    int len = 0;
    if (data != NULL) len = strlen(data);
    return COMM_sendFrame(fd, type, flags, len, data);
}

/**
 * Envia un missatge amb dades de longitud variable.
 * @param fd FD al que es vol enviar el missatge
 * @param type byte que indica el tipus de missatge
 * @param flags byte que conte els valors dels possibles flags del missatge
 * @param data punter a les dades a enviar
 * @param data_len longitud de les dades a enviar
 * @return bytes escrits al FD amb èxit. `-1` en cas d'error
 */
int COMM_sendMessageLen(int fd, uint8_t type, uint8_t flags, uint8_t *data, int data_len) {
    if (data_len < 0) return -1;
    return COMM_sendFrame(fd, type, flags, data_len, data);
}

/**
 * Llegeix un missatge del FD indicat. Llegeix 256 bytes de dades serialitzades del FD i les retorna en forma d'struct
 * @param fd FD del que es vol llegir
 * @param msg punter a un struct `COMM_Message` on guarda les dades rebudes
 * @return bytes llegits correctament del FD, `0` si s'ha llegit bé i l'altre extrem ha tancat el FD, `-1` en cas d'error en el `read()`
 */
int COMM_recieveMsg(int fd, COMM_Message *msg) {
    return COMM_recvFrame(fd, msg);
}


/**
 * Obre una connexió de escolta per acceptar connexions entrants.
 * @param ip adreça IP on escoltar
 * @param port port d'escolta
 * @param valor_max_connexions nombre màxim de connexions pendents
 * @return FD del socket obert o `-1` en cas d'error
 */
int COMM_openListenConn(char *ip, int port, int valor_max_connexions) {
    struct sockaddr_in s_addr;
    int fd_socket = -1;

    fd_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd_socket < 0) {
        print(ERR_SOCKET);
        return ERR_CODE_SOCKET;
    }

    int opt = 1;
    if (setsockopt(fd_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(fd_socket);
        return ERR_CODE_SOCKET;
    }

    memset(&s_addr, 0, sizeof(s_addr));
    s_addr.sin_family = AF_INET;
    s_addr.sin_port = htons(port);

    // s_addr.sin_addr.s_addr = INADDR_ANY;
    
    if (inet_pton(AF_INET, ip, &s_addr.sin_addr) <= 0) {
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
