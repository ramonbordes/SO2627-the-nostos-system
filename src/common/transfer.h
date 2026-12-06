/***********************************************
*
* @Purpose: Modul Trensfer per fer la transferencia de fitxers entre processos
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef _TRANSFER_H_
#define _TRANSFER_H_

#include <stdint.h>

#define TRANS_TAG_OBJECT "OBJECT"
#define TRANS_TAG_DELIVERY "DELIVERY"
#define TRANS_TAG_SIGNED "SIGNED"
#define TRANS_TAG_CLAIM "CLAIM"

/**
 * Envia el fitxer 'path' seguint el protocol (capçalera, READY, dades, ACK).
 * @param fd FD del socket pel q es vol transferir
 * @param path ruta completa del fitxer a transferir
 * @param tag "OBJECT", "DELIVERY", "SIGNED" o "CLAIM" tag del PROTOCOL
 * @param flags 0x80 si es una transferència de "resposta" o 0x00 (si no)
 * @return 1 si OK, 0 si error.
 */
int TRANSFER_send(int fd, char *path, char *tag, uint8_t flags);

/**
 * Rep un fitxer i el desa a 'dir/nom'.
 * @return el filename (cal free) o NULL si error.
 */
char *TRANSFER_recv(int fd, char *dir, char *tag);

#endif
