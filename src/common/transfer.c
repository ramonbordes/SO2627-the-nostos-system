#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdint.h>
#include "transfer.h"
#include "communication.h"
#include "utils.h"


static void transfer_send_error(int fd, uint8_t flags, char *error) {
    COMM_Message msg;

    if (COMM_sendMessage(fd, COMM_FILE_HEADER, flags | COMM_ERROR, error) > 0) {
        COMM_recieveMsg(fd, &msg);
    }
}

/**
 * Envia el fitxer local amb el nom indicat a la capçalera del protocol.
 */
int TRANSFER_send(int fd, char *files_dir, char *filename, char *transfer_filename, char *tag, uint8_t flags) {
    // TODO borrar el fitxer una vegada enviat???
    COMM_Message msg;
    char *buffer;

    char *path;
    asprintf(&path, "%s/%s", files_dir, filename);

    int f = open(path, O_RDONLY);
    if (f < 0) {
        free(path);
        transfer_send_error(fd, flags, "CANNOT_OPEN_FILE");
        return 0;
    }
    off_t file_size = lseek(f, 0, SEEK_END);
    if (file_size < 0 || lseek(f, 0, SEEK_SET) < 0) {
        close(f);
        free(path);
        transfer_send_error(fd, flags, "CANNOT_READ_FILE");
        return 0;
    }
    char *md5 = UTILS_md5Checksum(path);

    // {OBJECT|DELIVERY|SIGNED|CLAIM}&<transfer filename>&<FileSize>&<md5sum>
    asprintf(&buffer, "%s&%s&%ld&%s", tag, transfer_filename, (long)file_size, md5);
    COMM_sendMessage(fd, COMM_FILE_HEADER, flags, buffer);  // flags: 0x00 o 0x80
    free(buffer);
    free(md5);
    free(path);

    //READY
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_READY || msg.flags != COMM_RESPONSE) {
        close(f);
        return 0;
    }

    // dades en blocs de 253
    uint8_t bloc[COMM_MAX_DATA];
    int n;
    while ((n = read(f, bloc, COMM_MAX_DATA)) > 0) {
        COMM_sendMessageLen(fd, COMM_FILE_DATA, COMM_BINARY | flags, bloc, n);  // 0x02 | 0x80 -> 0xA0
    }
    close(f);

    //ACK
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_ACK) return 0;
    return msg.flags == COMM_RESPONSE;
}

/**
 * Rep un fitxer i el desa a 'dir/nom'.
 * @return el filename (cal free) o NULL si error.
 */
char *TRANSFER_recv(int fd, char *dir, char *tag) {
    COMM_Message msg;

    // <TAG>&<nom>&<mida>&<md5>
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_HEADER) return NULL;
    if (msg.flags & COMM_ERROR) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "SENDER_ERROR");
        return NULL;
    }
    char *dades = strndup((char *)msg.data, msg.data_len);
    int n_tok;
    char **tok = UTILS_splitString(dades, &n_tok, '&');
    free(dades);

    if (n_tok != 4 || strcmp(tok[0], tag) != 0 || !UTILS_isInteger(tok[2])) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "INVALID_HEADER");
        UTILS_freeStrings(tok, n_tok);
        return NULL;
    }
    char *filename = strdup(tok[1]);
    long mida = atol(tok[2]);
    char *path;
    asprintf(&path, "%s/%s", dir, filename);

    int f = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "CANNOT_CREATE_FILE");
        UTILS_freeStrings(tok, n_tok);
        free(filename);
        free(path);
        return NULL;
    }

    COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE, "READY");

    //dades
    long rebuts = 0;
    while (rebuts < mida && COMM_recieveMsg(fd, &msg) > 0 && msg.type == COMM_FILE_DATA && (msg.flags == COMM_BIN_RESPONSE || msg.flags == COMM_BINARY)) {
        write(f, msg.data, msg.data_len);
        rebuts += msg.data_len;
    }
    close(f);

    // comprovar i enviar ACK
    char *md5 = UTILS_md5Checksum(path);
    char *error = NULL;
    if (rebuts != mida) error = strdup("SIZE_ERROR");
    else if (md5 == NULL || strcmp(md5, tok[3]) != 0) error = strdup("MD5_ERROR");
    free(md5);
    UTILS_freeStrings(tok, n_tok);

    if (error != NULL) {
        COMM_sendMessage(fd, COMM_FILE_ACK, COMM_RESPONSE_ERR, error);
        free(error);

        unlink(path);
        free(path);
        free(filename);
        return NULL;
    }
    COMM_sendMessage(fd, COMM_FILE_ACK, COMM_RESPONSE, "OK");
    free(path);
    return filename;
}