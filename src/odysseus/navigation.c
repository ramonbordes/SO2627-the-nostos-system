#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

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
    NAV_Island island;
    island.name = strdup(name);
    island.ip = strdup(ip);
    island.port = port;
    island.adjacents = NULL;
    island.adjacent_count = 0;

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
        if (strcmp(current, map->islands[i].name) == 0) {
            NAV_Island *island = &(map->islands[i]);

            island->adjacents = (char **)realloc(island->adjacents, sizeof(char *) * (island->adjacent_count + 1));
            island->adjacents[island->adjacent_count] = strdup(adjacent);
            island->adjacent_count++;

            return 1;
        }
    }
    return 0;// si no existeix current
}

/**
 * Comprova si 2 illes són adjacents
 */
int NAV_isAdjacent(NAV_Map *map, char *current, char *adjacent) {
    for (int i = 0; i < map->count; i++) {
        if (strcmp(current, map->islands[i].name) == 0) {
            NAV_Island *aux = &(map->islands[i]);

            for (int j = 0; j < aux->adjacent_count; j++) {
                if (strcmp(adjacent, aux->adjacents[j]) == 0) return 1; // adjacents
            }
            return 0;   // no adjacents
        }
    }
    return -1;// no existeix current
}

/**
 * Retorna la info d'una illa de les guardades al mapa
 * @param map mapa amb les illes registrades
 * @param name nom de la illa a buscar
 * @return punter al struct NAV_Island de la illa (NULL si no existeix)
 */
NAV_Island *NAV_getIsland(NAV_Map *map, char *name) {
    for (int i = 0; i < map->count; i++) {
        if (strcmp(name, map->islands[i].name) == 0) {
            return &(map->islands[i]);
        }
    }
    return NULL;
}

/**
 * Allibera els recursos del mapa i el deixa buit.
 * @param map punter al mapa a alliberar
 */
void NAV_resetMap(NAV_Map *map) {
    for (int i = 0; i < map->count; i++) {
        free(map->islands[i].name);
        free(map->islands[i].ip);

        for (int j = 0; j < map->islands[i].adjacent_count; j++) {
            free(map->islands[i].adjacents[j]);
        }
        free(map->islands[i].adjacents);
    }
    free(map->islands);
    map->count = 0;
    map->islands = NULL;
}

