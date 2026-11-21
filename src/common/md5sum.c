#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "md5sum.h"


/*
 * @Purpose: Calcula l'MD5 d'un fitxer executant md5sum en un procés fill.
 * @Parameters: path = ruta del fitxer.
 * @Return: cadena de 32 caràcters (cal fer free) o NULL si hi ha error.
 */
char *calcula_md5(char *path) {
    int p[2];
    if (pipe(p) < 0) return NULL;

    pid_t pid = fork();
    if (pid < 0) {
        close(p[0]);
        close(p[1]);
        return NULL;
    }
    if (pid == 0) {
        // fill: la sortida de md5sum va a la pipe
        close(p[0]);
        dup2(p[1], STDOUT_FILENO);
        close(p[1]);
        execlp("md5sum", "md5sum", path, NULL);
        exit(1);
    }

    // pare: llegim els 32 caràcters del hash
    close(p[1]);
    char md5[33];
    int total = 0, n;
    while (total < 32 && (n = read(p[0], md5 + total, 32 - total)) > 0) {
        total += n;
    }
    close(p[0]);
    waitpid(pid, NULL, 0);

    if (total != 32) return NULL;
    md5[32] = '\0';
    return strdup(md5);
}


/*
 * @Purpose: Rep un fitxer pel protocol OBJECT (capçalera, READY, trames, ACK).
 * @Parameters: fd = socket; dir = carpeta on desar-lo; prefix = prefix del nom;
 *              nom_out = (sortida) nom original del fitxer, cal fer free.
 * @Return: ruta del fitxer desat (cal fer free) o NULL si falla.
 */
char *rep_fitxer(int fd, char *dir, char *prefix, char **nom_out) {
    COMM_Message msg;
    char *path = NULL;

    // 1. Capçalera: OBJECT&<FileName>&<FileSize>&<MD5SUM>
    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_OBJECT_HEADER) return NULL;

    char *dades = strndup((char *)msg.data, msg.data_len);
    char *save;
    char *tag  = strtok_r(dades, "&", &save);
    char *nom  = strtok_r(NULL, "&", &save);
    char *mida_s = strtok_r(NULL, "&", &save);
    char *md5  = strtok_r(NULL, "&", &save);
    if (tag == NULL || strcmp(tag, "OBJECT") != 0 || nom == NULL || mida_s == NULL || md5 == NULL) {
        free(dades);
        return NULL;
    }
    long mida = atol(mida_s);

    asprintf(&path, "%s/%s%s", dir, prefix, nom);
    int out = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) {
        free(dades);
        free(path);
        return NULL;
    }

    // 2. READY  
    /// TODO: format exacte segons l'enunciat
    COMM_sendMessage(fd, COMM_OBJECT_HEADER, COMM_RESPONSE, "READY");

    // 3. Trames de dades
    long rebuts = 0;
    while (rebuts < mida) {
        if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_OBJECT_DATA) break;
        write(out, msg.data, msg.data_len);
        rebuts += msg.data_len;
    }
    close(out);

    // 4. Comprovar MD5 i enviar ACK  
    /// TODO: format exacte segons l'enunciat
    char *md5_calc = (rebuts == mida) ? calcula_md5(path) : NULL;
    int ok = md5_calc != NULL && strcmp(md5_calc, md5) == 0;
    free(md5_calc);

    COMM_sendMessage(fd, COMM_OBJECT_DATA, ok ? COMM_RESPONSE : COMM_RESPONSE_ERR, ok ? "OK" : "MD5 mismatch");

    if (!ok) {
        unlink(path);
        free(path);
        free(dades);
        return NULL;
    }

    *nom_out = strdup(nom);
    free(dades);
    return path;
}