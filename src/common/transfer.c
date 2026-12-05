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
    // TODO borrar el fitxer una vegada enviat???
    COMM_Message msg;
    char *buffer;

    print("ENTROOOOOO md5\n");//debug
    char *md5 = UTILS_md5Checksum(path);
    if (md5 == NULL) return 0;

    char *filename; // Guarda el NOM (només nom) del fitxer
    int tok_count;
    char **tokens = UTILS_splitString(path, &tok_count, '/');
    if (tok_count == 0 || tokens == NULL) return 0;
    if (tok_count >= 1) filename = strdup(tokens[tok_count - 1]);

    UTILS_freeStrings(tokens, tok_count);

    int f = open(path, O_RDONLY);
    if (f < 0) {
        free(filename);
        return 0;
    }
    lseek(f, 0, SEEK_SET);
    int file_size = lseek(f, 0, SEEK_END);    // Mira la mida del fitxer

    print("EEEEEnviooo headerrrrr\n");//debug

    // {OBJECT|DELIVERY|SIGNED|CLAIM}&<FileName>&<FileSize>&<md5sum>
    asprintf(&buffer, "%s&%s&%d&%s", tag, filename, file_size, md5);
    COMM_sendMessage(fd, COMM_FILE_HEADER, flags, buffer);  // flags: 0x00 o 0x80
    free(filename);
    print(buffer);//debug
    print("\n");  //debug
    free(buffer);
    free(md5);

    //READY
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_READY || msg.flags != COMM_RESPONSE) {
        close(f);
        return 0;
    }

    print("Rebuuuuuut ready\n");//debug

    // dades en blocs de 253
    lseek(f, 0, SEEK_SET);  // torna l'offset al comencament
    uint8_t *bloc = malloc(sizeof(uint8_t) * COMM_MAX_DATA);

    int bytes_read;
    while ((bytes_read = read(f, bloc, COMM_MAX_DATA)) > 0) {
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
 * @return el filename (cal free) o NULL si error.
 */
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
    char *filename = strdup(tok[1]);
    long mida = atol(tok[2]);
    char *path;
    asprintf(&path, "%s/%s", dir, filename);

    int f = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0) {
        print("CACA can't open\n");//debug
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