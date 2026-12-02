#ifndef _NAVIGATION_H_
#define _NAVIGATION_H_

#include "../lib/sphragis.h"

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

//int NAV_addAdjacent(NAV_Map *map, char *current, char *adjacent);
int NAV_addRoute(NAV_Map *map, char *isl_1, char *isl_2);

/**
 * Comprova si 2 illes són adjacents
 * @return 1 si ho són, sino 0
 */
int NAV_isAdjacent(NAV_Map *map, char *current, char *adjacent);

/**
 * Retorna la info d'una illa de les guardades al mapa
 * @param map mapa amb les illes registrades
 * @param name nom de la illa a buscar
 * @return punter al struct NAV_Island de la illa (NULL si no existeix)
 */
//NAV_Island *NAV_getIsland(NAV_Map *map, char *name);

/**
 * Comprova si una illa està registrada al mapa
 * @param map punter al mapa
 * @param island_name nom de la illa
 * @return 1 si existeix, sino 0
 */
int NAV_isRegistered(NAV_Map *map, char *island_name);

/**
 * Troba la IP associada a una illa
 * @param map mapa de les illes registrades
 * @param island_name nom d ela illa a consultar
 * @return punter al struct NAV_Island de la illa (NULL si no existeix)
 */
char *NAV_getIP(NAV_Map *map, char *island_name);
/**
 * Troba el port associada a una illa
 * @param map mapa de les illes registrades
 * @param island_name nom d ela illa a consultar
 * @return port associat a la illa, -1 si no existeix la illa
 */
int NAV_getPort(NAV_Map *map, char *island_name);

/**
 * Allibera els recursos del mapa i el deixa buit.
 * @param map punter al mapa a alliberar
 */
void NAV_resetMap(NAV_Map *map);

void NAV_printMap(NAV_Map *map);

/**
 * Emmagatzema persistentment un mapa en un fitxer de text
 * @param map struct NAV_Map a persistir
 * @param save_path ruta del directori on es guardarà el fitxer
 * @return 1 si OK, 0 altrament
 */
int NAV_saveMap(NAV_Map *map, char *save_path);

/**
 * Carrega un mapa guardat en persistència
 * @param saved_path path del directori que conte el fitxer de mapa anomenat NAV_MAP_FILENAME
 * @return NAV_Map amb les dades persistents (pot ser buit)
 */
NAV_Map NAV_loadMap(char *saved_path);

#endif