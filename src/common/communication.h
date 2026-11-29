#ifndef _COMM_H_
#define _COMM_H_

#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>

// Flags del protocol
#define COMM_RESPONSE 0x80  // 1000 0000 bit 7
#define COMM_ERROR 0x40     // 0100 0000 bit 6
#define COMM_BINARY 0x20    // 0010 0000 bit 5
#define COMM_FLGS_MASK 0xE0 // 1110 0000 bits 4-0

#define COMM_RESPONSE_ERR (COMM_RESPONSE | COMM_ERROR)
#define COMM_BIN_RESPONSE (COMM_RESPONSE | COM_BINARY)

// tipus de trames
#define COMM_CONNECT 0x01       // connect ithaca
#define COMM_LIST_VOYAGES 0x02
#define COMM_ACCEPT 0x03
#define COMM_CLAIM 0x04
#define COMM_DISCONNECT 0x05    // desconnecta d'ithaca
#define COMM_DOCK 0x10          // arribada a una illa
#define COMM_LIST_MARKET 0x11
#define COMM_BUY 0x12
#define COMM_SELL 0x13
#define COMM_BUY_MAP 0x14
#define COMM_DELIVER 0x15
#define COMM_SAIL 0x16          // marxa d'una illa / tanca controladament
#define COMM_SEGELAR 0x17       // envia imatge segellada a Ithaca
// tipus missatges per transferencia fitxers
#define COMM_FILE_HEADER 0x20
#define COMM_FILE_READY 0x22
#define COMM_FILE_DATA 0x21
#define COMM_FILE_ACK 0x23

#define COMM_STR_OBJECT "OBJECT"
#define COMM_STR_DELIVERY "DELIVERY"
#define COMM_STR_SIGNED "SIGNED"

#define COMM_SERIAL_MSG_LEN 256
#define COMM_MAX_DATA 253

#define COMM_DATA_OK "OK"
#define COMM_DATA_WAIT "WAIT"
#define COMM_DATA_DOCKED "DOCKED"

typedef struct {
    uint8_t type;
    uint8_t flags;
    uint8_t data_len;
    char data[COMM_MAX_DATA];
} COMM_Message;

COMM_Message COMM_initMessage(uint8_t type, uint8_t flags, char *data);

/**
 * Obre una connexió TCP a una @IP i un PORT on espera connexions un servidor
 * @param ip    string contenint una @ IPv4
 * @param port  # port on el servidor espera la connexio
 * @return file descriptor del socket connectat o `-1` en cas d'error
 */
int COMM_clientConnectSocket(char *ip, int port);

/**
 * Serialitza i Envia un missatge pel File Descriptor especificat
 * @param fd FD al que es vol enviar el missatge
 * @param msg missatge en format de struct `COMM_Message` (sense serialitzar)
 * @return bytes escrits al FD amb èxit. `-1` en cas d'error
 */
int COMM_sendMsgStruct(int fd, COMM_Message msg);

/**
 * Serialitza i Envia un missatge pel File Descriptor especificat
 * @param fd FD al que es vol enviar el missatge
 * @param type byte que indica el tipus de missatge
 * @param flags byte que conte els valors dels possibles flags del missatge
 * @param data cadena de caràcters que conté les dades del missatge de llargada menor o igual a `253` chars
 * @return bytes escrits al FD amb èxit. `-1` en cas d'error
 */
int COMM_sendMessage(int fd, uint8_t type, uint8_t flags, char *data);

/**
 * Envia un missatge amb dades binàries de longitud exacta.
 * @param fd descriptor del socket
 * @param type tipus de trama
 * @param flags flags de la trama
 * @param data dades a enviar
 * @param length nombre de bytes vàlids
 * @return bytes escrits o -1 si falla
 */
int COMM_sendMessageLen(int fd, uint8_t type, uint8_t flags, uint8_t *data, int length);

/**
 * Llegeix un missatge del FD indicat. Llegeix 256 bytes de dades serialitzades del FD i les retorna en forma d'struct
 * @param fd FD del que es vol llegir
 * @param msg punter a un struct `COMM_Message` on guarda les dades rebudes
 * @return bytes llegits correctament del FD, `0` si s'ha llegit bé i l'altre extrem ha tancat el FD, `-1` en cas d'error en el `read()`
 */
int COMM_recieveMsg(int fd, COMM_Message *msg);

///TODO: comentari
int COM_openListenConn(char *ip, int port, int valor_max_connexions);

#endif 
