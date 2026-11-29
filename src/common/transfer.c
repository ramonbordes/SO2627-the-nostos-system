#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include "transfer.h"
#include "communication.h"
#include "utils.h"

// Envia el fitxer 'path' seguint el protocol (capçalera, READY, dades, ACK).
// tag: "OBJECT", "DELIVERY", "SIGNED" o "CLAIM"
// flags_cap: 0x80 o 0x00 | flags_dades: 0xA0 o 0x20
// Retorna 1 si OK, 0 si error.
int TRANSFER_send(int fd, char *path, char *nom, char *tag, int flags_cap, int flags_dades) {
    COMM_Message msg;
    char *buffer;

    int f = open(path, O_RDONLY);
    if (f < 0) return 0;
    struct stat st;
    fstat(f, &st);
    char *md5 = UTILS_md5Checksum(path);

    asprintf(&buffer, "%s&%s&%ld&%s", tag, nom, (long)st.st_size, md5);
    COMM_sendMessage(fd, COMM_FILE_HEADER, flags_cap, buffer);
    free(buffer);
    free(md5);

    //READY
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_READY || msg.flags != COMM_RESPONSE) {
        close(f);
        return 0;
    }

    // dades en blocs de 253
    uint8_t bloc[COMM_MAX_DATA];
    int n;
    while ((n = read(f, bloc, COMM_MAX_DATA)) > 0) {
        COMM_sendMessageLen(fd, COMM_FILE_DATA, flags_dades, bloc, n);
    }
    close(f);

    //ACK
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_ACK) return 0;
    return msg.flags == COMM_RESPONSE;
}

// Rep un fitxer i el desa a 'dir/nom'. Retorna el path (cal free) o NULL si error.
char *TRANSFER_recv(int fd, char *dir, char *tag) {
    COMM_Message msg;

    // <TAG>&<nom>&<mida>&<md5>
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_HEADER) return NULL;
    char *dades = strndup((char *)msg.data, msg.data_len);
    int n_tok;
    char **tok = UTILS_splitString(dades, &n_tok, '&');
    free(dades);

    if (n_tok != 4 || strcmp(tok[0], tag) != 0 || !UTILS_isInteger(tok[2])) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "INVALID_HEADER");
        UTILS_freeStrings(tok, n_tok);
        return NULL;
    }
    long mida = atol(tok[2]);
    char *path;
    asprintf(&path, "%s/%s", dir, tok[1]);

    int f = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "CANNOT_CREATE_FILE");
        UTILS_freeStrings(tok, n_tok);
        free(path);
        return NULL;
    }

   
    COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE, "READY");

    //dades
    long rebuts = 0;
    while (rebuts < mida && COMM_recieveMsg(fd, &msg) > 0 && msg.type == COMM_FILE_DATA) {
        write(f, msg.data, msg.data_len);
        rebuts += msg.data_len;
    }
    close(f);

    // comprovar i enviar ACK
    char *md5 = UTILS_md5Checksum(path);
    char *error = NULL;
    if (rebuts != mida) error = "SIZE_ERROR";
    else if (md5 == NULL || strcmp(md5, tok[3]) != 0) error = "MD5_ERROR";
    free(md5);
    UTILS_freeStrings(tok, n_tok);

    if (error != NULL) {
        COMM_sendMessage(fd, COMM_FILE_ACK, COMM_RESPONSE_ERR, error);
        unlink(path);
        free(path);
        return NULL;
    }
    COMM_sendMessage(fd, COMM_FILE_ACK, COMM_RESPONSE, "OK");
    return path;
}