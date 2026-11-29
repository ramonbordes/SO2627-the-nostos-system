#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "../common/utils.h"
#include "navigation.h"

/**
 * Crea un nou mapa buit
 * @return struct `NAV_Map` buit
 */
NAV_Map NAV_newMap() {
    NAV_Map map;
    map.count = 0;
    map.islands = NULL;
    return map;
}

/**
 * @return 1 si tot OK, 0 si error
 */
int NAV_addIsland(NAV_Map *map, char *name, char *ip, int port) {
    if (NAV_isRegistered(map, name)) {
        return 0;
    }

    NAV_Island island;
    island.data.name = strdup(name);
    island.data.known_island_count = 0;
    island.data.known_islands = NULL;

    island.ip = strdup(ip);
    island.port = port;

    map->islands = (NAV_Island *)realloc(map->islands, sizeof(NAV_Island) * (map->count + 1));
    if (map->islands == NULL) return 0;
    map->islands[map->count] = island;
    map->count++;
    return 1;
}

int NAV_getIslandCount(NAV_Map *map) {
    return map->count;
}

int NAV_addAdjacent(NAV_Map *map, char *current, char *adjacent) {
    for (int i = 0; i < map->count; i++) {
        if (strcmp(current, map->islands[i].data.name) == 0) {
            NAV_Island *nav = &(map->islands[i]);

            nav->data.known_islands = (char **)realloc(nav->data.known_islands, sizeof(char *) * (nav->data.known_island_count + 1));
            nav->data.known_islands[nav->data.known_island_count] = strdup(adjacent);
            nav->data.known_island_count++;

            return 1;
        }
    }
    return 0;// si no existeix current
}

/**
 * Afegeix una adjacència (ruta BIDIRECCIONAL entre la illa anomenada src i dest)
 * @param map
 * @param src
 * @param dest
 * @return 1 si OK, sino 0
 */
int NAV_addRoute(NAV_Map *map, char *isl_1, char *isl_2) {
    int added = 0;
    if (!NAV_isAdjacent(map, isl_1, isl_2)) {
        added = NAV_addAdjacent(map, isl_1, isl_2);
    }
    if (!NAV_isAdjacent(map, isl_2, isl_1)) {
        added = NAV_addAdjacent(map, isl_2, isl_1);
    }
    return added;
}

/**
 * Comprova si 2 illes són adjacents
 * @return 1 si ho són, sino 0
 */
int NAV_isAdjacent(NAV_Map *map, char *current, char *adjacent) {
    for (int i = 0; i < map->count; i++) {
        if (strcmp(current, map->islands[i].data.name) == 0) {
            NAV_Island *aux = &(map->islands[i]);

            for (int j = 0; j < aux->data.known_island_count; j++) {
                if (strcmp(adjacent, aux->data.known_islands[j]) == 0) return 1; // adjacents
            }
            return 0;   // no adjacents
        }
    }
    return 0;
}

/**
 * Comprova si una illa està registrada al mapa
 * @param map punter al mapa
 * @param island_name nom de la illa
 * @return 1 si existeix, sino 0
 */
int NAV_isRegistered(NAV_Map *map, char *island_name) {
    for (int i = 0; i < map->count; i++) {
        if (strcmp(island_name, map->islands[i].data.name) == 0) {
            return 1;
        }
    }
    return 0;
}

/**
 * Troba la IP associada a una illa
 * @param map mapa de les illes registrades
 * @param island_name nom d ela illa a consultar
 * @return cadena de la IP de la illa, NULL si no existeix
 */
char *NAV_getIP(NAV_Map *map, char *island_name) {
    for (int i = 0; i < map->count; i++) {
        if (strcmp(island_name, map->islands[i].data.name) == 0) {
            return map->islands[i].ip;
        }
    }
    return NULL;
}

/**
 * Troba el port associada a una illa
 * @param map mapa de les illes registrades
 * @param island_name nom d ela illa a consultar
 * @return port associat a la illa, -1 si no existeix la illa
 */
int NAV_getPort(NAV_Map *map, char *island_name) {
    for (int i = 0; i < map->count; i++) {
        if (strcmp(island_name, map->islands[i].data.name) == 0) {
            return map->islands[i].port;
        }
    }
    return -1;
}

/**
 * Allibera els recursos del mapa i el deixa buit.
 * @param map punter al mapa a alliberar
 */
void NAV_resetMap(NAV_Map *map) {
    for (int i = 0; i < map->count; i++) {
        free(map->islands[i].data.name);
        free(map->islands[i].ip);

        for (int j = 0; j < map->islands[i].data.known_island_count; j++) {
            free(map->islands[i].data.known_islands[j]);
        }
        free(map->islands[i].data.known_islands);
    }
    free(map->islands);
    map->count = 0;
    map->islands = NULL;
}

/**
 * Mostra el mapa fent servir la llibreria SPHRAGIS
 */
void NAV_printMap(NAV_Map *map) {
    SPHRAGIS_Island *islands;
    
    islands = (SPHRAGIS_Island *)malloc(sizeof(SPHRAGIS_Island) * map->count);
    for (int i = 0; i < map->count; i++) {
        islands[i] = map->islands[i].data;
    }

    int error = SPHRAGIS_display_map(islands, map->count);
    if (error != SPHRAGIS_OK) print("ERROR: Error displaying map\n");
    free(islands);
}
