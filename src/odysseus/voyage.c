#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "voyage.h"

/**
 * Inicialitza un viatge amb valors per defecte.
 * @return Estructura `VOY_Voyage` inicialitzada.
 */
VOY_Voyage VOY_initVoyage() {
    VOY_Voyage voyage;
    voyage.id = 0;
    voyage.object_name = NULL;
    voyage.destination = NULL;
    voyage.reward = 0;
    voyage.obj_filename = NULL;
    voyage.status = VOYAGE_NONE;
    return voyage;
}

/**
 * Activa un viatge.
 * @param id identificador del viatge
 * @param object nom de l'objecte
 * @param destination destinació del viatge
 * @param reward recompensa del viatge
 * @param obj_filename nom del fitxer de l'objecte
 * @param voyage punter al viatge a activar
 */
void VOY_activateVoyage(int id, char *object, char *destination, int reward, char *obj_filename, VOY_Voyage *voyage) {
    voyage->id = id;
    voyage->object_name = strdup(object);
    voyage->destination = strdup(destination);
    voyage->reward = reward;
    voyage->obj_filename = strdup(obj_filename);
    voyage->status = VOYAGE_ACTIVE;
}

/**
 * Entrega un viatge.
 * @param obj_filename nom del fitxer de l'objecte
 * @param voyage punter al viatge a entregar
 */
void VOY_deliverVoyage(char *obj_filename, VOY_Voyage *voyage) {
    free(voyage->obj_filename);
    voyage->obj_filename = strdup(obj_filename);
    voyage->status = VOYAGE_DELIVERED;
}
/**
 * Obtenir l'estat d'un viatge.
 * @param voyage punter al viatge
 * @return l'estat del viatge
 */
int VOY_getStatus(VOY_Voyage *voyage) {
    return voyage->status;
}

/**
 * Allibera la memòria d'un viatge.
 * @param v punter al viatge a alliberar
 */
void VOY_freeVoyage(VOY_Voyage *v) {
    free(v->object_name);
    free(v->destination);
    free(v->obj_filename);
}