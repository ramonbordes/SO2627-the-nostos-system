/***********************************************
*
* @Purpose: Capçaleres del mòdul Navigation, gestiona el mapa i les illes conegudes per Odysseus
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef _NAVIGATION_H_
#define _NAVIGATION_H_

#include "../lib/sphragis.h"


typedef struct {
    SPHRAGIS_Island data;   // Nom de l'illa i destinacions conegudes. 
    char *ip;               // Adreça IPv4 de l'illa. 
    int port;               // Port d'escolta de l'illa. 
} NAV_Island;               // Illa desada al mapa de rutes descobertes d'Odysseus.

typedef struct {
    NAV_Island *islands;    // Entrades de les illes. 
    int count;              // Nombre d'entrades de islands. 
} NAV_Map;                  //Col·lecció de mida dinàmica d'illes i rutes descobertes.

/**
 * Crea un nou mapa buit
 * @return Estructura `NAV_Map` buida.
 */
NAV_Map NAV_newMap(void);

/**
 * Afegeix una illa al mapa.
 * @param map punter al mapa on afegir l'illa
 * @param name nom de l'illa
 * @param ip IP de l'illa
 * @param port port de l'illa
 * @return 1 si s'ha afegit correctament, 0 si no s'ha pogut afegir.
 */
int NAV_addIsland(NAV_Map *map, char *name, char *ip, int port);

/**
 * Retorna en nombre de illes registrades al mapa
 * @param map punter al mapa a consultar
 * @return nombre d'illes registrades a `map`
 */
int NAV_getIslandCount(NAV_Map *map);

/**
 * Afegeix una adjacència bidireccional entre dues illes.
 * @param map Mapa que s'ha de modificar.
 * @param isl_1 Nom de la primera illa.
 * @param isl_2 Nom de la segona illa.
 * @return 1 si s'ha afegit l'adjacència; 0 altrament.
 */
int NAV_addRoute(NAV_Map *map, char *isl_1, char *isl_2);

/**
 * Comprova si 2 illes són adjacents
 * @param map Mapa on es consulta l'adjacència.
 * @param current Nom de la primera illa.
 * @param adjacent Nom de la segona illa.
 * @return 1 si les illes són adjacents; 0 altrament.
 */
int NAV_isAdjacent(NAV_Map *map, char *current, char *adjacent);

/**
 * Comprova si una illa està registrada al mapa
 * @param map Punter al mapa.
 * @param island_name Nom de l'illa que s'ha de cercar.
 * @return 1 si l'illa està registrada; 0 altrament.
 */
int NAV_isRegistered(NAV_Map *map, char *island_name);

/**
 * Troba la IP associada a una illa
 * @param map mapa de les illes registrades
 * @param island_name nom de la illa a consultar
 * @return cadena de la IP de la illa, NULL si no existeix
 */
char *NAV_getIP(NAV_Map *map, char *island_name);

/**
 * Troba el port associada a una illa
 * @param map mapa de les illes registrades
 * @param island_name nom de la illa a consultar
 * @return port associat a la illa, -1 si no existeix la illa
 */
int NAV_getPort(NAV_Map *map, char *island_name);

/**
 * Allibera els recursos del mapa i el deixa buit.
 * @param map punter al mapa a alliberar
 */
void NAV_resetMap(NAV_Map *map);

/**
 * Mostra el mapa fent servir la llibreria SPHRAGIS
 */
void NAV_printMap(NAV_Map *map);

#endif
