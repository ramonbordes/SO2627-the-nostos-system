#ifndef _COMM_H_
#define _COMM_H_

#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>

// Flags del protocol
#define COMM_REQUEST 0x00   // 0000 0000
#define COMM_BINARY 0x20    // 0010 0000 bit 5
#define COMM_ERROR 0x40     // 0100 0000 bit 6
#define COMM_RESPONSE 0x80  // 1000 0000 bit 7
#define COMM_FLGS_MASK 0xE0 // 1110 0000 bits 4-0

#define COMM_RESPONSE_ERR (COMM_RESPONSE | COMM_ERROR)
#define COMM_BIN_RESPONSE (COMM_RESPONSE | COMM_BINARY)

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
// tipus missatges per transferencia fitxers
#define COMM_FILE_HEADER 0x20
#define COMM_FILE_READY 0x22
#define COMM_FILE_DATA 0x21
#define COMM_FILE_ACK 0x23
// tipus de missatge d'error
#define COMM_NACK 0x7F

#define COMM_DATA_OK "OK"
#define COMM_DATA_WAIT "WAIT"
#define COMM_DATA_DOCKED "DOCKED"

#define COMM_FRAME_LEN 256
#define COMM_HEADER_LEN 3
#define COMM_DATA_LEN 253

// Per controlar STATUS de retorn funcions
#define COMM_STAT_OK 1
#define COMM_STAT_ERR_PROTO 0
#define COMM_STAT_ERR_SOCK -1


typedef struct {
    uint8_t type;                    // Tipus de missatge.
    uint8_t flags;                   // Indicadors de petició/resposta, dades binàries i error.
    int data_len;                    // Nombre de bytes vàlids de data.
    char data[COMM_DATA_LEN + 1];    // Contingut amb un NUL final per als missatges de text.
} COMM_Message;

/**
 */
int COMM_clientConnectSocket(char *ip, int port);

/**
 * @brief Crea, associa i posa a escoltar un socket TCP.
 * @pre ip és una adreça IPv4 local, port és vàlid i valor_max_connexions > 0.
 * @post Si l'operació té èxit, el socket retornat queda a l'escolta.
 * @param ip Adreça IPv4 local a associar.
 * @param port Port local a associar.
 * @param valor_max_connexions Nombre màxim de connexions pendents.
 * @return Descriptor del socket a l'escolta, o -1 si hi ha un error.
 */
int COMM_openListenConn(char *ip, int port, int valor_max_connexions);

/**
 * @brief Serialitza i escriu una trama de protocol de mida fixa.
 * @pre fd està obert; len és entre 0 i COMM_DATA_LEN; data conté len bytes
 *      si len és diferent de zero.
 * @post S'intenta escriure la trama completa; una escriptura parcial es notifica
 *       com a error encara que ja s'hagin escrit alguns bytes.
 * @param fd Socket connectat.
 * @param type Tipus de missatge.
 * @param flags Indicadors del missatge.
 * @param len Longitud del contingut en bytes.
 * @param data Contingut, que pot ser NULL si len és zero.
 * @return COMM_FRAME_LEN si s'ha escrit tota la trama, o -1 si hi ha un error o una escriptura parcial.
 */
int COMM_sendFrame(int fd, uint8_t type, uint8_t flags, int len, const void *data);

/**
 * @brief Llegeix i descodifica com a màxim una trama de protocol de mida fixa.
 * @pre fd està obert i msg apunta a espai d'emmagatzematge modificable.
 * @post Si es llegeixen bytes, msg es descodifica a partir del buffer llegit, que
 *       s'omple amb zeros per als bytes que no retorna l'única crida a read.
 * @param fd Socket connectat.
 * @param msg Destinació del missatge descodificat.
 * @return Nombre de bytes llegits (pot ser inferior a COMM_FRAME_LEN), 0 si hi ha
 *         EOF, o -1 si hi ha un error.
 */
int COMM_recvFrame(int fd, COMM_Message *msg);

/**
 * @brief Envia un missatge de text en una trama de protocol.
 * @pre fd està obert; data és NULL o una cadena de com a màxim COMM_DATA_LEN bytes.
 * @post Si l'operació té èxit, s'ha escrit una trama completa.
 * @param fd Socket connectat.
 * @param type Tipus de missatge.
 * @param flags Indicadors del missatge.
 * @param data Contingut de text, o NULL si és buit.
 * @return COMM_FRAME_LEN si s'ha escrit tota la trama, o -1 si hi ha un error o una escriptura parcial.
 */
int COMM_sendMessage(int fd, uint8_t type, uint8_t flags, char *data);

/**
 * @brief Envia un missatge amb un contingut de longitud exacta, incloses dades binàries.
 * @pre fd està obert; data conté data_len bytes si data_len és diferent de zero, i
 *      data_len és entre 0 i COMM_DATA_LEN.
 * @post Si l'operació té èxit, s'ha escrit una trama completa.
 * @param fd Socket connectat.
 * @param type Tipus de missatge.
 * @param flags Indicadors del missatge.
 * @param data Bytes del contingut.
 * @param data_len Nombre de bytes vàlids del contingut.
 * @return COMM_FRAME_LEN si s'ha escrit tota la trama, o -1 si hi ha un error o una escriptura parcial.
 */
int COMM_sendMessageLen(int fd, uint8_t type, uint8_t flags, uint8_t *data, int data_len);

/**
 * @brief Llegeix un missatge d'un socket.
 * @pre fd està obert i msg apunta a espai d'emmagatzematge modificable.
 * @post Si es llegeixen bytes, msg conté el buffer descodificat.
 * @param fd Socket connectat.
 * @param msg Destinació del missatge rebut.
 * @return Nombre de bytes llegits, 0 en arribar a EOF, o -1 si hi ha un error.
 */
int COMM_recieveMsg(int fd, COMM_Message *msg);

#endif