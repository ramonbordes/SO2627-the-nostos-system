#include "terminal.h"

#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "../common/utils.h"
#include "../common/communication.h"

#define PROMPT "\n$ "
#define CMD_CONNECT "CONNECT ITHACA"
#define CMD_LIST_VOYAGES "LIST VOYAGES"
#define CMD_ACCEPT "ACCEPT" // ACCEPT <#>
#define CMD_SAIL "SAIL" // SAIL <Island>
#define CMD_MAP "MAP"
#define CMD_LIST_MARKET "LIST MARKET"
#define CMD_BUY "BUY"   // BUY <product> <amount>
#define CMD_SELL "SELL" // SELL <product> <amount>
#define CMD_STATUS "STATUS"
#define CMD_DELIVER "DELILVER"
#define CMD_CLAIM "CLAIM"

char *TERM_getCommand() {
    print(PROMPT);
    return UTILS_read_until(STDIN_FILENO, '\n');
}

int TERM_parseCommand(char *cmd, int *count, char ***args) {
    char *command = UTILS_trimString(cmd);
    UTILS_toUpperCase(command);

    *args = UTILS_splitString(command, count, ' ');
    free(command);

    if (*count == 0) return OPTN_UNKNOWN;

    /*char *buff;
    asprintf(&buff, "[debug] # args = %d\n", count);
    print(buff);
    free(buff);*/

    if (*count == 2) {
        if (!strcmp((*args)[0], "CONNECT") && !strcmp((*args)[1], "ITHACA")) return OPTN_CONNECT_ITHACA;
        if (!strcmp((*args)[0], "LIST")) {
            if (!strcmp((*args)[1], "VOYAGES")) return OPTN_LIST_VOYAGES;
            if (!strcmp((*args)[1], "MARKET")) return OPTN_LIST_MARKET;
        }
    }
    if (!strcmp((*args)[0], "ACCEPT")) {
        if (*count == 2 && UTILS_isInteger((*args)[1])) return OPTN_ACCEPT;
        else print("Usage: ACCEPT <ID>\n");
    }
    if (!strcmp((*args)[0], "SAIL")) {
        if (*count == 2) return OPTN_SAIL;
        else print("Usage: SAIL <Island>\n");
    }
    if (!strcmp((*args)[0], "BUY")) {
        if (*count == 3 && UTILS_isInteger((*args)[2])) return OPTN_BUY;
        else print("Usage: BUY <product> <amount>\n");
    }
    if (!strcmp((*args)[0], "SELL")) {
        if (*count == 3 && UTILS_isInteger((*args)[2])) return OPTN_SELL;
        else print("Usage: SELL <product> <amount>\n");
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