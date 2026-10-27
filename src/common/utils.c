#include "utils.h"

#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

/**
 * Llegeix caracters d'un FD fins encontrar un caracter concreto
 * @param fd file descriptor del fitxer a llegir
 * @param delimiter caracter que marca el final de la lectura
 * @return punter a la cadena llegida (delimitador no inclòs) o NULL (si falla)
 */
char *UTILS_read_until(int fd, char delimiter){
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
 * Comprova si una string esta formada exclusivament per nombres enters
 * @param str string a comprovar
 * @return 1 si és un enter vàlid, sino 0
 */
int UTILS_isInteger(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if ((str[i] < '0' || str[i] > '9')) {
            char *buffer;
            asprintf(&buffer, "debuug: [%d]", str[i]);
            print(buffer);
            free(buffer);
            return 0;
        }
    }
    return 1;
}

/**
 * Treu els espais, tabuladors, retorns de carro o retorns de línia d'una string
 * @param str string a "trimejar"
 * @return punter a una nova string "trimejada"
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
 * @param str String a convertir a Majúscules
 */
void UTILS_toUpperCase(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= 'a' && str[i] <= 'z') str[i] = str[i] - ('a' - 'A');
    }
}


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

char **UTILS_splitString(char *str, int *count, char delimitador) {
    char **tokens = NULL;
    *count = 0;
    int start = 0, end = 0;
    while (str[start] != '\0') {
        while (str[start] == delimitador) start++;
        end = start;
        while (str[end] != '\0' && str[end] != delimitador) end++;

        if (start != end) {
            tokens = (char **)realloc(tokens, sizeof(char * ) * (*count + 1));
            tokens[*count] = UTILS_copyString(str, start, end);
            (*count)++;
        }
        
        start = end;
    }

    return tokens;
}

///TODO: mirar si esta be del tot em dou de tmb posar le fd


int UTILS_crear_socket_servidor(int port) {
    int sockfd;
    int opt = 1;
    struct sockaddr_in server_addr;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        print("Error creating socket\n");
        return -1;
    }

    ///TODO: quan es desconecta un odiseus i despres es torna a conectar que retori tot com abans

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        print("Error binding socket\n");
        close(sockfd);
        return -1;
    }

    if (listen(sockfd, 5) < 0) {
        print("Error listening on socket\n");
        close(sockfd);
        return -1;
    }

    return sockfd;
}