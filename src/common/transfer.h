#ifndef _TRANSFER_H_
#define _TRANSFER_H_

// Envia el fitxer 'path' seguint el protocol (capçalera, READY, dades, ACK).
// tag: "OBJECT", "DELIVERY", "SIGNED" o "CLAIM"
// flags_cap: 0x80 o 0x00 | flags_dades: 0xA0 o 0x20
// Retorna 1 si OK, 0 si error.
int TRANSFER_send(int fd, char *path, char *nom, char *tag, int flags_cap, int flags_dades);

// Rep un fitxer i el desa a 'dir/nom'. Retorna el path (cal free) o NULL si error.
char *TRANSFER_recv(int fd, char *dir, char *tag);

#endif
