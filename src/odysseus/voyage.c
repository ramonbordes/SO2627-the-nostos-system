/***********************************************
*
* @Purpose: Modul Voyage gestiona el viatje actiu d'Odysseus i el persisteix en un fitxer
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "../common/utils.h"
#include "voyage.h"

#define VOY_STR_ACTIVE "ACTIVE"
#define VOY_STR_DELIVERED "DELIVERED"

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
    *v = VOY_initVoyage();
}

/**
 * Reseteja el voyage persistent (esborra `voyage.dat` i l'objecte `.png` de la missió)
 * assumeix que els 2 fitxers estan emmagatzemats al mateix directori `dir_path`. També
 * reseteja l'estat i allibera les daddes del voyage actual.
 * @param dir_path ruta del directori on es guarda `voyage.dat`
 * @param v punter al voyage actual
 */
void VOY_resetVoyage(char *dir_path, VOY_Voyage *v) {
    char *path;
    asprintf(&path, "%s/%s", dir_path, VOYAGE_FILENAME);
    unlink(path);
    free(path);
    // Elimina el fitxer de la missió si en tenia
    if (v->status != VOYAGE_NONE && v->obj_filename != NULL) {
        asprintf(&path, "%s/%s", dir_path, v->obj_filename);
        unlink(path);
        free(path);
    }

    VOY_freeVoyage(v);
}

/**
 * Guarda les dades del Voyage en un fitxer persistent voyage.dat
 * @param dir_path path del directori on es guardarà el fitxer
 * @param v punter al VOY_Voyage a emmagatzemar
 * @return `1` si OK, `0` si error o el voyage està desactivat
 */
int VOY_saveVoyage(char *dir_path, VOY_Voyage *v) {
    if (v->status == VOYAGE_NONE) {
        VOY_resetVoyage(dir_path, v);
        return 0;
    }

    char *path;
    asprintf(&path, "%s/%s", dir_path, VOYAGE_FILENAME);

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0664);
    free(path);
    if (fd == -1) return 0;

    char *buf;
    asprintf(&buf, "%d;%s;%s;%s;%d;%s\n",   // <ID>;<ObjectName>;<FileName>;<Destination>;<Reward>;<STATUS>
        v->id,
        v->object_name,
        v->obj_filename,
        v->destination,
        v->reward,
        v->status == VOYAGE_DELIVERED ? VOY_STR_DELIVERED : VOY_STR_ACTIVE // Si fos NONE, ja ha retornat 0 al principi
    );
    write(fd, buf, strlen(buf));
    free(buf);
    close(fd);

    return 1;
}

/**
 * Carrega un viatje persistit anteriorment
 * @param dir_path ruta del directori dir_path on està guardat voyage.dat
 * @param v punter a l'struct VOY_Voyage a persistir
 * @return `1` si OK, `0` si error
 */
int VOY_loadVoyage(char *dir_path, VOY_Voyage *v) {
    *v = VOY_initVoyage();

    char *path;
    asprintf(&path, "%s/%s", dir_path, VOYAGE_FILENAME);

    int fd = open(path, O_RDONLY);
    free(path);
    if (fd == -1) return 0;

    char *buf = UTILS_readUntil(fd, '\n');
    close(fd);
    if (buf == NULL) return 0;

    char *aux = UTILS_trimString(buf);
    free(buf);
    if (aux == NULL) return 0;

    int tok_count;
    char **tokens = UTILS_splitString(aux, &tok_count, ';');
    free(aux);
    if (tok_count != 6 || tokens == NULL || !UTILS_isInteger(tokens[0]) || !UTILS_isInteger(tokens[4])) {
        if (tokens != NULL) UTILS_freeStrings(tokens, tok_count);
        return 0;
    }

    v->id = atoi(tokens[0]);
    v->object_name = strdup(tokens[1]);
    v->obj_filename = strdup(tokens[2]);
    v->destination = strdup(tokens[3]);
    v->reward = atoi(tokens[4]);
    // Comprova q l'estatus guardat sigui ACTIVE | DELIVERED
    if (!strcmp(tokens[5], VOY_STR_ACTIVE)) v->status = VOYAGE_ACTIVE;
    else if (!strcmp(tokens[5], VOY_STR_DELIVERED)) v->status = VOYAGE_DELIVERED;
    else {
        VOY_freeVoyage(v);
        UTILS_freeStrings(tokens, tok_count);
        return 0;
    }

    // Comprova que el fitxer de la missio segueix al directori
    char *obj_path;
    asprintf(&obj_path, "%s/%s", dir_path, v->obj_filename);
    int obj_fd = open(obj_path, O_RDONLY);
    free(obj_path);
    if (obj_fd == -1) {
        VOY_freeVoyage(v);
        UTILS_freeStrings(tokens, tok_count);
        return 0;
    }
    close(obj_fd);

    UTILS_freeStrings(tokens, tok_count);

    return 1;
}