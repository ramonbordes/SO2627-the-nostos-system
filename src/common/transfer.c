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
#include "md5sum.h"

#define T_HEADER 0x20
#define T_DATA   0x21
#define T_READY  0x22
#define T_ACK    0x23
#define OK_F     0x80
#define ERR_F    0xC0
#define BLOC     253

int TRANSFER_send(int fd, char *path, char *nom, char *tag, int flags_cap, int flags_dades) {
    COMM_Message msg;
    char *buffer;

    int f = open(path, O_RDONLY);
    if (f < 0) return 0;
    struct stat st;
    fstat(f, &st);
    char *md5 = MD5SUM_calcula_md5(path);

    asprintf(&buffer, "%s&%s&%ld&%s", tag, nom, (long)st.st_size, md5);
    COMM_sendMessage(fd, T_HEADER, flags_cap, buffer);
    free(buffer);
    free(md5);

    //READY
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != T_READY || msg.flags != OK_F) {
        close(f);
        return 0;
    }

    // dades en blocs de 253
    char bloc[BLOC];
    int n;
    while ((n = read(f, bloc, BLOC)) > 0) {
        COMM_sendMessageLen(fd, T_DATA, flags_dades, bloc, n);
    }
    close(f);

    //ACK
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != T_ACK) return 0;
    return msg.flags == OK_F;
}

char *TRANSFER_recv(int fd, char *dir, char *tag) {
    COMM_Message msg;

    // <TAG>&<nom>&<mida>&<md5>
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != T_HEADER) return NULL;
    char *dades = strndup((char *)msg.data, msg.data_len);
    int n_tok;
    char **tok = UTILS_splitString(dades, &n_tok, '&');
    free(dades);

    if (n_tok != 4 || strcmp(tok[0], tag) != 0 || !UTILS_isInteger(tok[2])) {
        COMM_sendMessage(fd, T_READY, ERR_F, "INVALID_HEADER");
        UTILS_freeStrings(tok, n_tok);
        return NULL;
    }
    long mida = atol(tok[2]);
    char *path;
    asprintf(&path, "%s/%s", dir, tok[1]);

    int f = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0) {
        COMM_sendMessage(fd, T_READY, ERR_F, "CANNOT_CREATE_FILE");
        UTILS_freeStrings(tok, n_tok);
        free(path);
        return NULL;
    }

   
    COMM_sendMessage(fd, T_READY, OK_F, "READY");

    //dades
    long rebuts = 0;
    while (rebuts < mida && COMM_recieveMsg(fd, &msg) > 0 && msg.type == T_DATA) {
        write(f, msg.data, msg.data_len);
        rebuts += msg.data_len;
    }
    close(f);

    // comprovar i enviar ACK
    char *md5 = MD5SUM_calcula_md5(path);
    char *error = NULL;
    if (rebuts != mida) error = "SIZE_ERROR";
    else if (md5 == NULL || strcmp(md5, tok[3]) != 0) error = "MD5_ERROR";
    free(md5);
    UTILS_freeStrings(tok, n_tok);

    if (error != NULL) {
        COMM_sendMessage(fd, T_ACK, ERR_F, error);
        unlink(path);
        free(path);
        return NULL;
    }
    COMM_sendMessage(fd, T_ACK, OK_F, "OK");
    return path;
}