#ifndef _NAVIGATION_H_
#define _NAVIGATION_H_

typedef struct {
    //char *name;
    //char **adjacents;
    //int adjacent_count;
    SPHRAGIS_Island data;
    char *ip;
    int port;
} NAV_Island;

typedef struct {
    NAV_Island *islands;
    int count;
} NAV_Map;

// funcions
NAV_Map NAV_newMap();

int NAV_addIsland(NAV_Map *map, char *name, char *ip, int port);

int NAV_getIslandCount(NAV_Map *map);

int NAV_addAdjacent(NAV_Map *map, char *current, char *adjacent);
/**
 * Comprova si 2 illes són adjacents
 */
int NAV_isAdjacent(NAV_Map *map, char *current, char *adjacent);

/**
 * Retorna la info d'una illa de les guardades al mapa
 * @param map mapa amb les illes registrades
 * @param name nom de la illa a buscar
 * @return punter al struct NAV_Island de la illa (NULL si no existeix)
 */
NAV_Island *NAV_getIsland(NAV_Map *map, char *name);

/**
 * Allibera els recursos del mapa i el deixa buit.
 * @param map punter al mapa a alliberar
 */
void NAV_resetMap(NAV_Map *map);

#endif