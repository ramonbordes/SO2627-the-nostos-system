/***********************************************
*
* @Purpose: Modul d'utilitats general usat per quasi tots els altres mòduls i processos
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef _UTILS_H_
#define _UTILS_H_

#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define print(x) write(STDOUT_FILENO, x, strlen(x))

////////////// colors
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"
#define RESET "\033[0m"

/**
 * Llegeix caracters d'un FD fins encontrar un caracter concreto
 * @param fd file descriptor del fitxer a llegir
 * @param delimiter caracter que marca el final de la lectura
 * @return punter a la cadena llegida (delimitador no inclòs) o NULL (si falla)
 */
char *UTILS_readUntil(int fd, char delimiter);

/**
 * Comprova si una string esta formada exclusivament per nombres enters
 * @param str string a comprovar
 * @return 1 si és un enter vàlid, sino 0
 */
int UTILS_isInteger(char *str);

/**
 * Treu els espais, tabuladors, retorns de carro o retorns de línia d'una string
 * @param str string a "trimejar"
 * @return punter a una nova string "trimejada"
 */
char *UTILS_trimString(char *str);

/**
 * Converteix les majúscules d'una cadena a minúscules
 * @param str String a convertir a minúscules
 */
void UTILS_toLowerCase(char *str);

/**
 * Converteix les minúscules d'una cadena a majúscules
 * @param str String a convertir a Majúscules
 */
void UTILS_toUpperCase(char *str);

/**
 * Duplica i converteix a majúscules una cadena
 * @param src cadena base
 * @return punter a la nova cadena en majúscules
 */
char *UTILS_dupToUpperCase(char *src);

/**
 * Divideix una string a partir d'un caràcter delimitador
 * @param str string a dividir
 * @param count punter al # de divisions que s'han fet
 * @param delimitador caràcter delimitador de les divisions
 * @return array dinàmic d'strings resultants de la divisió
 */
char **UTILS_splitString(char *str, int *count, char delimitador);

/**
 * Allibera la memòria d'un array dinàmic d'strings dinàmiques.
 * @param strings array dinàmic d'strings dinàmiques
 * @param count # d'strings dinàmiques contenides en `strings`
 */
void UTILS_freeStrings(char **strings, int count);

/**
 * Crea un directori executant la comanda mkdir amb fork + exec.
 * @param dir_path path del directori a crear.
 * @return `1` si el directori existeix o s'ha creat correctament, `0` si hi ha error.
 */
int UTILS_createDir(char *dir_path);

/**
 * Calcula l'MD5 d'un fitxer.
 * @param path ruta del fitxer.
 * @return Cadena de 32 caràcters o NULL si hi ha error.
 */
char *UTILS_md5Checksum(char *path);

#endif