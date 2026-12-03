#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <strings.h>
#include "island_conn.h"

IC_IslandConn IC_initConn() {
    IslandConn isl_conn;
    isl_conn.fd = -1;
    isl_conn.name = NULL;
    return isl_conn;
}

IC_IslandConn IC_newConn(int fd, char *name) {
    IslandConn isl_conn;
    isl_conn.fd = fd;
    isl_conn.name = strdup(name);
    return isl_conn;
}

void IC_closeConn(IC_IslandConn *isl_conn) {
    close(isl_conn->fd);
    isl_conn->fd = -1;
    free(isl_conn->name);
    isl_conn->name = NULL;
}

/**
 * @param isl_conn
 * @return `IC_OFF` Si està desconnectat, `IC_ON_ITHACA` si està a Ithaca, `IC_ON_ISLAND` si està a una Island genèrica
 */
int IC_getLocation(IC_Islandisl_conn isl_conn) {
    if (isl_conn.name == NULL) return IC_OFF;
    if (!strcasecmp(isl_conn.name, "Ithaca")) return IC_ON_ITHACA;
    return IC_ON_ISLAND;
}
