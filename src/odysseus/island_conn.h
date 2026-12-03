#ifndef _ISLAND_CONN_H_
#define _ISLAND_CONN_H_

#define IC_OFF 0
#define IC_ON_ITHACA 1
#define IC_ON_ISLAND 2

typedef struct {
    int fd;
    char *name;
} IC_IslandConn;

IC_IslandConn IC_initConn();

IC_IslandConn IC_newConn(int fd, char *name);

void IC_closeConn(IC_IslandConn *isl_conn);

/**
 * @param isl_conn
 * @return `IC_OFF` Si està desconnectat, `IC_ON_ITHACA` si està a Ithaca, `IC_ON_ISLAND` si està a una Island genèrica
 */
int IC_getLocation(IC_IslandConn isl_conn);

#endif