#ifndef _NAVIGATION_H_
#define _NAVIGATION_H_

#include "../lib/sphragis.h"

/* Illa desada al mapa de rutes descobertes d'Odysseus. */
typedef struct {
    SPHRAGIS_Island data; // Nom de l'illa i destinacions conegudes. 
    char *ip;             // Adreça IPv4 de l'illa. 
    int port;             // Port d'escolta de l'illa. 
} NAV_Island;

/* Col·lecció de mida dinàmica d'illes i rutes descobertes. */
typedef struct {
    NAV_Island *islands; // Entrades de les illes. 
    int count;           // Nombre d'entrades de islands. 
} NAV_Map;

/**
 * @brief Crea un mapa buit.
 * @pre Cap.
 * @post El mapa retornat no conté cap illa.
 * @return Valor d'un mapa buit.
 */
NAV_Map NAV_newMap(void);

/**
 * @brief Registra una illa al mapa.
 * @pre map, name i ip són vàlids; port és dins del rang de ports TCP.
 * @post Si l'operació té èxit, s'afegeix l'illa al mapa.
 * @param map Mapa que es modifica.
 * @param name Nom de l'illa.
 * @param ip Adreça IPv4 de l'illa.
 * @param port Port d'escolta de l'illa.
 * @return 1 si l'operació té èxit, 0 si l'illa ja existeix o falla la reserva de memòria.
 */
int NAV_addIsland(NAV_Map *map, char *name, char *ip, int port);

/**
 * @brief Retorna el nombre d'illes registrades.
 * @pre map apunta a un mapa inicialitzat.
 * @post El mapa no es modifica.
 * @param map Mapa que es consulta.
 * @return Nombre d'illes.
 */
int NAV_getIslandCount(NAV_Map *map);

/**
 * @brief Afegeix una ruta bidireccional entre dues illes registrades.
 * @pre map està inicialitzat i els noms de totes dues illes hi són registrats.
 * @post Si la ruta no existeix, es desa en totes dues direccions.
 * @param map Mapa que es modifica.
 * @param isl_1 Nom de la primera illa.
 * @param isl_2 Nom de la segona illa.
 * @return 1 si s'ha afegit una ruta, 0 si no s'ha pogut afegir en cap direcció.
 */
int NAV_addRoute(NAV_Map *map, char *isl_1, char *isl_2);

/**
 * @brief Comprova si dues illes són adjacents.
 * @pre map, current i adjacent són vàlids.
 * @post El mapa no es modifica.
 * @param map Mapa que es consulta.
 * @param current Nom de l'illa d'origen.
 * @param adjacent Nom de la possible destinació.
 * @return 1 si són adjacents, 0 altrament.
 */
int NAV_isAdjacent(NAV_Map *map, char *current, char *adjacent);

/**
 * @brief Comprova si una illa està registrada.
 * @pre map i island_name són vàlids.
 * @post El mapa no es modifica.
 * @param map Mapa que es consulta.
 * @param island_name Nom de l'illa que s'ha de cercar.
 * @return 1 si està registrada, 0 altrament.
 */
int NAV_isRegistered(NAV_Map *map, char *island_name);

/**
 * @brief Retorna l'adreça IP associada a una illa.
 * @pre map i island_name són vàlids.
 * @post El mapa no es modifica.
 * @param map Mapa que es consulta.
 * @param island_name Nom de l'illa que s'ha de cercar.
 * @return Punter prestat a la cadena de l'IP, o NULL si l'illa no hi és.
 */
char *NAV_getIP(NAV_Map *map, char *island_name);

/**
 * @brief Retorna el port associat a una illa.
 * @pre map i island_name són vàlids.
 * @post El mapa no es modifica.
 * @param map Mapa que es consulta.
 * @param island_name Nom de l'illa que s'ha de cercar.
 * @return Número de port, o -1 si l'illa no hi és.
 */
int NAV_getPort(NAV_Map *map, char *island_name);

/**
 * @brief Allibera la memòria pròpia del mapa i el deixa buit.
 * @pre map apunta a un mapa inicialitzat.
 * @post S'alliberen totes les cadenes i matrius pròpies.
 * @param map Mapa que s'ha de reinicialitzar.
 * @return Cap valor.
 */
void NAV_resetMap(NAV_Map *map);

/**
 * @brief Mostra el mapa amb la biblioteca SPHRAGIS.
 * @pre map apunta a un mapa inicialitzat.
 * @post El mapa no es modifica.
 * @param map Mapa que s'ha de mostrar.
 * @return Cap valor.
 */
void NAV_printMap(NAV_Map *map);

/**
 * @brief Desa el mapa al fitxer map.dat dins de save_path.
 * @pre map està inicialitzat i save_path identifica un directori on es pot escriure.
 * @post Si l'operació té èxit, el fitxer persistent reflecteix el contingut del mapa.
 * @param map Mapa que s'ha de desar.
 * @param save_path Directori on s'ha de desar el mapa.
 * @return 1 si l'operació té èxit, 0 si hi ha un error.
 */
int NAV_saveMap(NAV_Map *map, char *save_path);

/**
 * @brief Carrega un mapa desat prèviament.
 * @pre saved_path apunta a la ruta d'un directori acabada en NUL.
 * @post El mapa retornat és propietari de les entrades reservades.
 * @param saved_path Directori que conté map.dat.
 * @return Mapa carregat, o un mapa buit si no es pot obrir el fitxer.
 */
NAV_Map NAV_loadMap(char *saved_path);

#endif
