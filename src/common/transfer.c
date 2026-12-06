/***********************************************
*
* @Purpose: Modul Trensfer per fer la transferencia de fitxers entre processos
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "transfer.h"
#include "communication.h"
#include "utils.h"

/**
 * Envia el fitxer 'path' seguint el protocol (capçalera, READY, dades, ACK).
 * @param fd FD del socket pel q es vol transferir
 * @param path ruta completa del fitxer a transferir
 * @param tag "OBJECT", "DELIVERY", "SIGNED" o "CLAIM" tag del PROTOCOL
 * @param flags 0x80 si es una transferència de "resposta" o 0x00 (si no)
 * @return 1 si OK, 0 si error.
 */
int TRANSFER_send(int fd, char *path, char *tag, uint8_t flags) {
    COMM_Message msg;
    char *buffer;

    char *md5 = UTILS_md5Checksum(path);
    if (md5 == NULL) return 0;

    int tok_count = 0;
    char **tokens = UTILS_splitString(path, &tok_count, '/');
    if (tok_count == 0 || tokens == NULL) {
        if (tokens != NULL) UTILS_freeStrings(tokens, tok_count);
        free(md5);
        return 0;
    }
    char *filename = strdup(tokens[tok_count - 1]);
    UTILS_freeStrings(tokens, tok_count);
    if (filename == NULL) {
        free(md5);
        return 0;
    }

    int f = open(path, O_RDONLY);
    if (f < 0) {
        free(md5);
        free(filename);
        return 0;
    }
    off_t file_size = lseek(f, 0, SEEK_END);
    if (file_size <= 0) {
        close(f);
        free(md5);
        free(filename);
        return 0;
    }

    // {OBJECT|DELIVERY|SIGNED|CLAIM}&<FileName>&<FileSize>&<md5sum>
    asprintf(&buffer, "%s&%s&%ld&%s", tag, filename, (long)file_size, md5);
    int sent = COMM_sendMessage(fd, COMM_FILE_HEADER, flags, buffer);
    free(filename);
    free(buffer);
    free(md5);
    if (sent <= 0) {
        close(f);
        return 0;
    }

    // READY
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_READY || msg.flags != COMM_RESPONSE) {
        close(f);
        return 0;
    }

    // dades en blocs de 253 bytes
    lseek(f, 0, SEEK_SET);
    uint8_t *bloc = malloc(COMM_DATA_LEN);
    if (bloc == NULL) {
        close(f);
        return 0;
    }
    
    int bytes_read;
    while ((bytes_read = read(f, bloc, COMM_DATA_LEN)) > 0) {
        if (COMM_sendMessageLen(fd, COMM_FILE_DATA, COMM_BINARY | flags, bloc, bytes_read) <= 0) {
            close(f);
            free(bloc);
            return 0;
        }
    }
    // bytes_read == 0 --> EOF (-1 si error)
    close(f);
    free(bloc);
    if (bytes_read < 0) return 0;

    //ACK
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_ACK) return 0;
    return msg.flags == COMM_RESPONSE;
}

/**
 * Rep un fitxer i el desa a 'dir/nom'.
 * @param fd
 * @param dir
 * @param tag
 * @return el filename (cal free) o NULL si error.
 */
char *TRANSFER_recv(int fd, char *dir, char *tag) {
    COMM_Message msg;

    uint8_t expect_header_flgs = (!strcmp(tag, TRANS_TAG_OBJECT) || !strcmp(tag, TRANS_TAG_SIGNED)) ? COMM_RESPONSE : COMM_REQUEST;
    uint8_t expect_data_flgs = COMM_BINARY | expect_header_flgs;

    // <TAG>&<nom>&<mida>&<md5>
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_HEADER) return NULL;
    if (msg.flags != expect_header_flgs) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "INVALID_FLAGS");
        return NULL;
    }

    char *dades = strndup(msg.data, msg.data_len);
    int n_tok = 0;
    char **tok = UTILS_splitString(dades, &n_tok, '&');
    free(dades);

    if (n_tok != 4 || strcmp(tok[0], tag) != 0 || !UTILS_isInteger(tok[2])) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "INVALID_HEADER");
        UTILS_freeStrings(tok, n_tok);
        return NULL;
    }

    long mida = atol(tok[2]);
    if (mida <= 0) {
        COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE_ERR, "INVALID_HEADER");
        UTILS_freeStrings(tok, n_tok);
        return NULL;
    }

    char *filename = strdup(tok[1]);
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

    if (COMM_sendMessage(fd, COMM_FILE_READY, COMM_RESPONSE, "READY") <= 0) {
        close(f);
        unlink(path);
        UTILS_freeStrings(tok, n_tok);
        free(filename);
        free(path);
        return NULL;
    }

    sleep(0);
    //dades
    long rebuts = 0;
    while (rebuts < mida && COMM_recieveMsg(fd, &msg) > 0 && msg.type == COMM_FILE_DATA && msg.flags == expect_data_flgs && msg.data_len > 0) {
        if (write(f, msg.data, msg.data_len) != msg.data_len) break;
        rebuts += msg.data_len;
        sleep(0);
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

    if (COMM_sendMessage(fd, COMM_FILE_ACK, COMM_RESPONSE, "OK") <= 0) {
        unlink(path);
        free(path);
        free(filename);
        return NULL;
    }
    free(path);
    return filename;
}