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
char *read_until(int fd, char delimiter){
    int count = 0, bytes_read;
    char aux = delimiter + 1;
    char *buffer = NULL;

    while(aux != delimiter){

        bytes_read = read(fd, &aux, 1);
        
        if(bytes_read <= 0) {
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
int isInteger(char *str) {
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
char *trimString(char *str) {
    char *new = NULL;
    int len = 0;
    int i = 0;
    while (str[i] != '\0' && (str[i] == ' ' || str[i] == '\r' || str[i] == '\t' || str[i] == '\n')) i++;
    int j = 0;
    while (str[i] != '\0' && str[i] != ' ' && str[i] != '\r' && str[i] != '\t' && str[i] != '\n') {
        new = (char *)realloc(new, sizeof(char) * len + 2);
        len++;
        new[j] = str[i];
        i++;
        j++;
    }
    new[j] = '\0';
    return new;
}

/**
 * Converteix les minúscules d'una cadena a majúscules
 * @param str String a convertir a Majúscules
 */
void toUpperCase(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] >= 'a' && str[i] <= 'z') str[i] = str[i] - ('a' - 'A');
    }
}