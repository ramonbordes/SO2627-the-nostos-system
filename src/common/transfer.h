#ifndef _TRANSFER_H_
#define _TRANSFER_H_

#include <stdint.h>

#define TRANS_TAG_OBJECT "OBJECT"
#define TRANS_TAG_DELIVERY "DELIVERY"
#define TRANS_TAG_SIGNED "SIGNED"
#define TRANS_TAG_CLAIM "CLAIM"


int TRANSFER_send(int fd, char *files_dir, char *filename, char *transfer_filename, char *tag, uint8_t flags);

/**
 * Rep un fitxer i el desa a 'dir/nom'.
 * @return el nom del fitxer (cal free) o NULL si error.
 */
char *TRANSFER_recv(int fd, char *dir, char *tag);

#endif
