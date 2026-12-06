/***********************************************
*
* @Purpose: Modul Voyage gestiona el viatje actiu d'Odysseus i el persisteix en un fitxer
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef _VOYAGE_H_
#define _VOYAGE_H_

#define VOYAGE_FILENAME "voyage.dat"

#define VOYAGE_NONE 0
#define VOYAGE_ACTIVE 1
#define VOYAGE_DELIVERED 2

typedef struct {
    int id;
    char *object_name;  // Nom objecte
    char *destination;  // Nom illa desti
    int reward;
    // ---------------- fase 3
    char *obj_filename;
    int status; // { NONE | ACTIVE | DELIVERED }
} VOY_Voyage;

/**
 * Inicialitza un viatge amb valors per defecte.
 * @return Estructura `VOY_Voyage` inicialitzada.
 */
VOY_Voyage VOY_initVoyage();

/**
 * Activa un viatge.
 * @param id identificador del viatge
 * @param object nom de l'objecte
 * @param destination destinació del viatge
 * @param reward recompensa del viatge
 * @param obj_filename nom del fitxer de l'objecte
 * @param voyage punter al viatge a activar
 */
void VOY_activateVoyage(int id, char *object, char *destination, int reward, char *obj_filename, VOY_Voyage *voyage);

/**
 * Entrega un viatge.
 * @param obj_filename nom del fitxer de l'objecte
 * @param voyage punter al viatge a entregar
 */
void VOY_deliverVoyage(char *obj_filename, VOY_Voyage *voyage);

/**
 * Allibera la memòria d'un viatge.
 * @param v punter al viatge a alliberar
 */
void VOY_freeVoyage(VOY_Voyage *v);

/**
 * Reseteja el voyage persistent (esborra `voyage.dat` i l'objecte `.png` de la missió)
 * assumeix que els 2 fitxers estan emmagatzemats al mateix directori `dir_path`. També
 * reseteja l'estat i allibera les daddes del voyage actual.
 * @param dir_path ruta del directori on es guarda `voyage.dat`
 * @param v punter al voyage actual
 */
void VOY_resetVoyage(char *dir_path, VOY_Voyage *v);

/**
 * Guarda les dades del Voyage en un fitxer persistent voyage.dat
 * @param dir_path path del directori on es guardarà el fitxer
 * @param v punter al VOY_Voyage a emmagatzemar
 * @return `1` si OK, `0` si error o el voyage està desactivat
 */
int VOY_saveVoyage(char *dir_path, VOY_Voyage *v);

/**
 * Carrega un viatje persistit anteriorment
 * @param dir_path ruta del directori dir_path on està guardat voyage.dat
 * @param v punter a l'struct VOY_Voyage a persistir
 * @return `1` si OK, `0` si error
 */
int VOY_loadVoyage(char *dir_path, VOY_Voyage *v);

#endif