/***********************************************
*
* @Purpose: Modul d'utilitats general usat per quasi tots els altres mòduls i processos
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

#include "utils.h"

/**
 * Llegeix caràcters d'un descriptor de fitxer fins a trobar un caràcter determinat.
 * @param fd Descriptor del fitxer que s'ha de llegir.
 * @param delimiter caracter que marca el final de la lectura
 * @return punter a la cadena llegida (delimitador no inclòs) o NULL (si falla)
 */
char *UTILS_readUntil(int fd, char delimiter){
    int count = 0, bytes_read;
    char aux = delimiter + 1;
    char *buffer = NULL;

    while(aux != delimiter){

        bytes_read = read(fd, &aux, 1);
        
        if(bytes_read <= 0) {
            if (count > 0) {
                buffer[count] = '\0';
                return buffer;
            }
            if(buffer) free(buffer);
            return NULL;
        }
        
        buffer = realloc(buffer, sizeof(char) * (count + 2)); 
        if(!buffer) return NULL;
        
        buffer[count] = aux;
        count++;
    }
    buffer[count - 1] = '\0'; 

    return buffer;
}

/**
 * Comprova si una cadena està formada exclusivament per dígits.
 * @param str Cadena que s'ha de comprovar.
 * @return 1 si la cadena només conté dígits; 0 en cas contrari.
 */
int UTILS_isInteger(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if ((str[i] < '0' || str[i] > '9')) {
    
            return 0;
        }
    }
    return 1;
}

/**
 * Elimina els espais en blanc dels extrems d'una cadena.
 * @param str Cadena que s'ha de retallar.
 * @return Punter a una cadena nova sense espais als extrems.
 */
char *UTILS_trimString(char *str) {
    if (str == NULL) return NULL;

    char *new = NULL;
    if (str[0] == '\0') {
        return strdup("");
    }
    int start = 0;
    int end = strlen(str) - 1;

    while (start <= end && (str[start] == ' ' || str[start] == '\t' || str[start] == '\r' || str[start] == '\n')) start++;
    while (end >= start && (str[end] == ' ' || str[end] == '\t' || str[end] == '\r' || str[end] == '\n')) end--;

    new = (char *)malloc(sizeof(char) * (end - start + 2));
    
    int i = 0;
    int j = start;
    while (j <= end) {
        new[i] = str[j];
        i++;
        j++;
    }
    new[i] = '\0';
    
    return new;
}

/**
 * Converteix les minúscules d'una cadena a majúscules
 * @param str Cadena que s'ha de convertir a majúscules.
 */
void UTILS_toUpperCase(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= 'a' && str[i] <= 'z') str[i] = str[i] - ('a' - 'A');
    }
}

/**
 * Duplica i converteix a majúscules una cadena
 * @param src Cadena d'origen.
 * @return Punter a la cadena nova en majúscules.
 */
char *UTILS_dupToUpperCase(char *src) {
    char *dest = strdup(src);
    UTILS_toUpperCase(dest);
    return dest;
}

/**
 * Converteix les majúscules d'una cadena a minúscules
 * @param str Cadena que s'ha de convertir a minúscules.
 */
void UTILS_toLowerCase(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= 'A' && str[i] <= 'Z') str[i] = str[i] + ('a' - 'A');
    }
}


/**
 * Copia una subcadena en un espai reservat dinàmicament.
 * @pre origin acaba en NUL; 0 <= start <= end.
 * @post origin no es modifica.
 * @return Subcadena reservada dinàmicament, o NULL si falla la reserva de memòria.
 */
static char *UTILS_copyString(char *origin, int start, int end) {
    char *dest = NULL;
    int count = 0;
    int i = start;
    while (i < end && origin[i] != '\0') {
        dest = (char *)realloc(dest, sizeof(char) * (count + 2));
        dest[count] = origin[i];
        i++;
        count++;
    }
    dest[count] = '\0';

    return dest;
}

/**
 * Divideix una cadena a partir d'un caràcter delimitador.
 * @param str Cadena que s'ha de dividir.
 * @param count Punter on s'emmagatzema el nombre de fragments.
 * @param delimitador Caràcter que separa els fragments.
 * @return Vector dinàmic amb les cadenes resultants de la divisió.
 */
char **UTILS_splitString(char *str, int *count, char delimitador) {
    if (str == NULL) return NULL;

    char **tokens = NULL;
    *count = 0;
    int start = 0, end = 0;
    while (str[start] != '\0') {
        while (str[start] != '\0' && str[start] == delimitador) start++;
        end = start;
        while (str[end] != '\0' && str[end] != delimitador) end++;

        if (start != end) {
            tokens = (char **)realloc(tokens, sizeof(char * ) * (*count + 1));
            if (tokens == NULL) return NULL;
            tokens[*count] = UTILS_copyString(str, start, end);
            (*count)++;
        }
        
        start = end;
    }

    return tokens;
}

/**
 * Allibera la memòria d'un array dinàmic d'strings dinàmiques.
 * @param strings array dinàmic d'strings dinàmiques
 * @param count # d'strings dinàmiques contenides en `strings`
 */
void UTILS_freeStrings(char **strings, int count) {
    for (int i = 0; i < count; i++) free(strings[i]);
    free(strings);
}

/**
 * Crea un directori executant la comanda mkdir amb fork + exec.
 * @param dir_path path del directori a crear.
 * @return `1` si el directori existeix o s'ha creat correctament, `0` si hi ha error.
 */
int UTILS_createDir(char *dir_path) {
    pid_t pid = fork();
    if (pid < 0) {
        print("Error creating process for mkdir.\n");
        return 0;
    }

    if (pid == 0) {
        // FILL: executa mkdir -p <dir>
        execlp("mkdir", "mkdir", "-p", dir_path, NULL);  // -p fa que no doni error si el directori ja existeix

        // només arriba aquí si execlp falla
        print("Error executing mkdir.\n");
        exit(1);
    }
    // pid > 0 (PID del fill)

    // PARE: espera que el fill acabi
    int status;
    waitpid(pid, &status, 0);
    // comprovem que el fill ha acabat bé (exit 0)
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        return 1;
    }
    print("Error creating claims directory.\n");
    return 0;
}

/**
 * Calcula l'MD5 d'un fitxer.
 * @param path ruta del fitxer.
 * @return Cadena de 32 caràcters o NULL si hi ha error.
 */
char *UTILS_md5Checksum(char *path) {
    int pipe_fd[2];
    if (pipe(pipe_fd) < 0) return NULL;

    pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return NULL;
    }
    if (pid == 0) {
        close(pipe_fd[0]);
        dup2(pipe_fd[1], STDOUT_FILENO);
        close(pipe_fd[1]);
        execlp("md5sum", "md5sum", path, NULL);
        exit(1);
    }

    close(pipe_fd[1]);
    char md5[33];
    int total = 0;
    while (total < 32) {
        int read_bytes = read(pipe_fd[0], md5 + total, 32 - total);
        if (read_bytes <= 0) break;
        total += read_bytes;
    }
    close(pipe_fd[0]);
    waitpid(pid, NULL, 0);

    if (total != 32) return NULL;
    md5[32] = '\0';
    return strdup(md5);
}