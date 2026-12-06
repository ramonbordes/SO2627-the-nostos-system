/***********************************************
*
* @Purpose: Modul Terminal per parsejar les comandes de la terminal d'Odysseus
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

#include "terminal.h"
#include "../common/utils.h"

#define PROMPT "\n$ "

/**
 * Obtenir el command introduït per l'usuari.
 * @return el command introduït
 */
char *TERM_getCommand() {
    print(PROMPT);
    return UTILS_readUntil(STDIN_FILENO, '\n');
}

/**
 * Analitza un command.
 * @param cmd command a analitzar
 * @param count punter al nombre de paràmetres
 * @param args punter a l'array de paràmetres
 * @return el tipus de command
 */
int TERM_parseCommand(char *cmd, int *count, char ***args) {
    char *command = UTILS_trimString(cmd);
    char *aux;
    int optn;

    *args = UTILS_splitString(command, count, ' ');
    free(command);

    if (*count == 0 || *args == NULL) return OPTN_UNKNOWN;
    
    UTILS_toUpperCase((*args)[0]);

    if (*count == 2) {
        UTILS_toUpperCase((*args)[1]);
        if (!strcmp((*args)[0], "CONNECT") && !strcmp((*args)[1], "ITHACA")) return OPTN_CONNECT_ITHACA;
        if (!strcmp((*args)[0], "LIST")) {
            if (!strcmp((*args)[1], "VOYAGES")) return OPTN_LIST_VOYAGES;
            if (!strcmp((*args)[1], "MARKET")) return OPTN_LIST_MARKET;
        }
    }
    if (!strcmp((*args)[0], "ACCEPT")) {
        if (*count == 2 && UTILS_isInteger((*args)[1])) return OPTN_ACCEPT;
        else {
            print("Usage: ACCEPT <ID>\n");
            return OPTN_UNKNOWN;
        }
    }
    if (!strcmp((*args)[0], "SAIL")) {
        if (*count == 2) return OPTN_SAIL;
        else {
            print("Usage: SAIL <Island>\n");
            return OPTN_UNKNOWN;
        }
    }
    if (!strcmp((*args)[0], "BUY")) {
        if (*count == 3 && UTILS_isInteger((*args)[2]) && atoi((*args)[2]) > 0) {
            aux = UTILS_dupToUpperCase((*args)[1]);

            if (!strcmp(aux, "MAP")) optn = OPTN_BUY_MAP;
            else optn = OPTN_BUY;
            
            free(aux);
            return optn;
        } else {
            print("Usage: BUY <product> <amount>\n");
            return OPTN_UNKNOWN;
        }
    }
    if (!strcmp((*args)[0], "SELL")) {
        if (*count == 3 && UTILS_isInteger((*args)[2]) && atoi((*args)[2]) > 0) return OPTN_SELL;
        else {
            print("Usage: SELL <product> <amount>\n");
            return OPTN_UNKNOWN;
        }
    }
    if (*count == 1) {
        if (!strcmp((*args)[0], "MAP")) return OPTN_MAP;         // MAP
        if (!strcmp((*args)[0], "STATUS")) return OPTN_STATUS;   // STATUS
        if (!strcmp((*args)[0], "DELIVER")) return OPTN_DELIVER; // DELIVER
        if (!strcmp((*args)[0], "CLAIM")) return OPTN_CLAIM;     // CLAIM
    }

    print("Unknown command\n");
    return OPTN_UNKNOWN;
}