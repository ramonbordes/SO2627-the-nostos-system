#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "../common/utils.h"
#include "navigation.h"

#define NAV_MAP_FILENAME "map.dat"

/**
 * Crea un nou mapa buit
 * @return Estructura `NAV_Map` buida.
 */
NAV_Map NAV_newMap() {
    NAV_Map map;
    map.count = 0;
    map.islands = NULL;
    return map;
}

/**
 * Afegeix una illa al mapa.
 * @param map punter al mapa on afegir l'illa
 * @param name nom de l'illa
 * @param ip IP de l'illa
 * @param port port de l'illa
 * @return 1 si s'ha afegit correctament, 0 si no s'ha pogut afegir.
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
/**
 * Afegeix una illa al mapa.
 * @param map punter al mapa on afegir l'illa
 * @param name nom de l'illa
 * @param ip IP de l'illa
 * @param port port de l'illa
 * @return 1 si s'ha afegit correctament, 0 si no s'ha pogut afegir.
 */

int NAV_getIslandCount(NAV_Map *map) {
    return map->count;
}

/**
 * Afegeix una ruta d'anada a una illa registrada.
 * @pre map està inicialitzat; current i adjacent són noms d'illa vàlids.
 * @post Si l'operació té èxit, adjacent s'afegeix a les destinacions de current.
 * @return 1 si s'ha afegit, 0 si current no està registrada.
 */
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
    return 0; // Si no existeix l'illa actual.
}

/**
 * Afegeix una adjacència bidireccional entre dues illes.
 * @param map Mapa que s'ha de modificar.
 * @param isl_1 Nom de la primera illa.
 * @param isl_2 Nom de la segona illa.
 * @return 1 si s'ha afegit l'adjacència; 0 altrament.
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
 * @param map Mapa on es consulta l'adjacència.
 * @param current Nom de la primera illa.
 * @param adjacent Nom de la segona illa.
 * @return 1 si les illes són adjacents; 0 altrament.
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
 * @param map Punter al mapa.
 * @param island_name Nom de l'illa que s'ha de cercar.
 * @return 1 si l'illa està registrada; 0 altrament.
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

///////////////////////// persistencia

/**
 * Emmagatzema persistentment un mapa en un fitxer de text
 * @param map Mapa que s'ha de desar.
 * @param save_path Ruta del directori on es desarà el fitxer.
 * @return 1 si s'ha desat correctament; 0 si s'ha produït un error.
 */
int NAV_saveMap(NAV_Map *map, char *save_path) {
    char *file_path;
    asprintf(&file_path, "%s/%s", save_path, NAV_MAP_FILENAME);

    // Si el mapa està buit, simplement elimina el fitxer
    if (map->count == 0) {
        unlink(file_path);
        free(file_path);
        return 1;
    }

    int fd = open(file_path, O_WRONLY | O_CREAT | O_TRUNC, 0664);
    if (fd == -1) {
        free(file_path);
        return 0;
    }
    free(file_path);

    char *buf;
    for (int i = 0; i < map->count; i++) {
        NAV_Island isl = map->islands[i];

        // Escriu una entrada amb el format: <Illa>;<IP>;<Port>[;Illa coneguda]...

        asprintf(&buf, "%s;%s;%d", isl.data.name, isl.ip, isl.port);
        write(fd, buf, strlen(buf));
        free(buf);

        for (int j = 0; j < isl.data.known_island_count; j++) {
            asprintf(&buf, ";%s", isl.data.known_islands[j]);
            write(fd, buf, strlen(buf));
            free(buf);
        }

        write(fd, "\n", strlen("\n"));
    }

    close(fd);
    return 1;
}

/**
 * Carrega un mapa guardat en persistència
 * @param saved_path path del directori que conte el fitxer de mapa anomenat NAV_MAP_FILENAME
 * @return NAV_Map amb les dades persistents (pot ser buit)
 */
NAV_Map NAV_loadMap(char *saved_path) {
    char *path;
    asprintf(&path, "%s/%s", saved_path, NAV_MAP_FILENAME);

    int fd = open(path, O_RDONLY);
    free(path);
    if (fd == -1) return NAV_newMap();

    // Si existeix el fitxer amb dades:
    NAV_Map map = NAV_newMap();

    char *line;
    while (1) {
        line = UTILS_readUntil(fd, '\n');
        if (line == NULL) break;

        int token_count;
        char **tokens = UTILS_splitString(line, &token_count, ';');
        if (tokens == NULL || (tokens != NULL && token_count < 3)) {
            free(line);
            break;
        }

        NAV_addIsland(&map, tokens[0], tokens[1], atoi(tokens[2]));
        for (int i = 3; i < token_count; i++) {
            NAV_addAdjacent(&map, tokens[0], tokens[i]);
        }

        UTILS_freeStrings(tokens, token_count);
        free(line);
    }

    return map;
}