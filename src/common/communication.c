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

COMM_Message COMM_initMessage(uint8_t type, uint8_t flags, char *data) {
    COMM_Message msg;
    memset(&msg, 0, sizeof(COMM_Message));
    msg.type = type;
    msg.flags = flags;
    msg.data_len = (uint8_t)strlen(data);
    if (msg.data_len > COMM_MAX_DATA) msg.data_len = COMM_MAX_DATA;
    strncpy(msg.data, data, COMM_MAX_DATA);
    msg.data[COMM_MAX_DATA - 1] = '\0'; // per si de cas

    return msg;
}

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
 * Transforma un struct `COMM_Message` a un format serialitzat d'exactament `256` Bytes
 * @param msg struct `COMM_Message` a serialitzar
 * @return array de bytes `uint8_t` de 256B amb les dades del struct `msg` serialitzades
 */
uint8_t *COMM_serializeMsg(COMM_Message msg) {
    uint8_t *serial_data = (uint8_t *)malloc(sizeof(uint8_t) * COMM_SERIAL_MSG_LEN);
    if (serial_data == NULL) return serial_data;
    memset(serial_data, 0x00, sizeof(uint8_t) * COMM_SERIAL_MSG_LEN);

    serial_data[0] = msg.type;
    serial_data[1] = msg.flags & COMM_FLGS_MASK;
    serial_data[2] = msg.data_len;
    int i = 3;
    int j = 0;

    while (j < msg.data_len && i < COMM_SERIAL_MSG_LEN) {
        serial_data[i++] = msg.data[j++];
    }
    while (i < COMM_SERIAL_MSG_LEN) serial_data[i++] = 0x00;
    return serial_data;
}
/**
 * Transforma un array de 256 bytes de dades serialitzades a l'struct `COMM_Message`
 * @param serial_data array de 256 bytes on:
 *      byte 0: type
 *      byte 1: flags
 *      byte 2: data_len
 *      següents `data_len` bytes: data
 * @return `COMM_Message` es
 */
COMM_Message COMM_deserializeMsg(uint8_t *serial_data) {
    COMM_Message msg;
    memset(&msg, 0, sizeof(COMM_Message));
    if (serial_data == NULL) return msg;

    msg.type = serial_data[0];
    msg.flags = serial_data[1];
    msg.flags &= COMM_FLGS_MASK;
    msg.data_len = serial_data[2];
    if (msg.data_len > COMM_MAX_DATA) msg.data_len = COMM_MAX_DATA;
    for (int i = 0; i < msg.data_len; i++) msg.data[i] = serial_data[3 + i];

    return msg;
}

/**
 * Serialitza i Envia un missatge pel File Descriptor especificat
 * @param fd FD al que es vol enviar el missatge
 * @param msg struct `COMM_Message` amb el missatge a enviar
 * @return bytes escrits al FD amb èxit. `-1` en cas d'error
 */
int COMM_sendMsgStruct(int fd, COMM_Message msg) {
    uint8_t *serial_msg = COMM_serializeMsg(msg);
    if (serial_msg == NULL) return -1;
    int bytes_written = write(fd, serial_msg, sizeof(uint8_t) * COMM_SERIAL_MSG_LEN);
    free(serial_msg);
    return bytes_written;
}

/*void debugPrint(COMM_Message msg) {
    char *buffer;
    asprintf(&buffer, "TYPE: 0x%02x,  FLAGS: 0x%02x, DATA_LEN: %d, DATA: <%s>\n", msg.type, msg.flags, msg.data_len, msg.data);
    print(buffer);
    free(buffer);
}*/

/**
 * Serialitza i Envia un missatge pel File Descriptor especificat
 * @param fd FD al que es vol enviar el missatge
 * @param type byte que indica el tipus de missatge
 * @param flags byte que conte els valors dels possibles flags del missatge
 * @param data cadena de caràcters que conté les dades del missatge de llargada menor o igual a `253` chars
 * @return bytes escrits al FD amb èxit. `-1` en cas d'error
 */
int COMM_sendMessage(int fd, uint8_t type, uint8_t flags, char *data) {
    COMM_Message msg;
    msg.type = type;
    msg.flags = flags;
    msg.data_len = strlen(data);
    if (msg.data_len > COMM_MAX_DATA) msg.data_len = COMM_MAX_DATA;
    strncpy(msg.data, data, COMM_MAX_DATA);

    uint8_t *serial_msg = COMM_serializeMsg(msg);
    if (serial_msg == NULL) return -1;
    int bytes_written = write(fd, serial_msg, sizeof(uint8_t) * COMM_SERIAL_MSG_LEN);
    free(serial_msg);

    return bytes_written;
}

int COMM_sendRawMsg(int fd, uint8_t type, uint8_t flags, uint8_t *raw_data, int data_len);// TODO canviar prototip
/**
 * 
 */
int COMM_sendMessageLen(int fd, uint8_t type, uint8_t flags, uint8_t *data, int length) {
    COMM_Message msg;
    memset(&msg, 0, sizeof(COMM_Message));
    msg.type = type;
    msg.flags = flags;
    if (length < 0) return -1;
    if (length > COMM_MAX_DATA) length = COMM_MAX_DATA; 
    msg.data_len = (uint8_t)length;
    memcpy(msg.data, data, length);

    uint8_t *serial_msg = COMM_serializeMsg(msg);
    if (serial_msg == NULL) return -1;
    int bytes_written = write(fd, serial_msg, COMM_SERIAL_MSG_LEN);
    free(serial_msg);
    return bytes_written;
}

/**
 * Llegeix un missatge del FD indicat. Llegeix 256 bytes de dades serialitzades del FD i les retorna en forma d'struct
 * @param fd FD del que es vol llegir
 * @param msg punter a un struct `COMM_Message` on guarda les dades rebudes
 * @return bytes llegits correctament del FD, `0` si s'ha llegit bé i l'altre extrem ha tancat el FD, `-1` en cas d'error en el `read()`
 */
int COMM_recieveMsg(int fd, COMM_Message *msg) {
    uint8_t serial_msg[COMM_SERIAL_MSG_LEN];
    int bytes_read = read(fd, serial_msg, sizeof(uint8_t) * COMM_SERIAL_MSG_LEN);
    if (bytes_read > 0) *msg = COMM_deserializeMsg(serial_msg);
    
    return bytes_read;
}


int COMM_openListenConn(char *ip, int port, int valor_max_connexions) {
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
