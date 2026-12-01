#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "voyage.h"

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

void VOY_activateVoyage(int id, char *object, char *destination, int reward, char *obj_filename, VOY_Voyage *voyage) {
    voyage->id = id;
    voyage->object_name = strdup(object);
    voyage->destination = strdup(destination);
    voyage->reward = reward;
    voyage->obj_filename = strdup(obj_filename);
    voyage->status = VOYAGE_ACTIVE;
}

void VOY_deliverVoyage(char *obj_filename, VOY_Voyage *voyage) {
    free(voyage->obj_filename);
    voyage->obj_filename = strdup(obj_filename);
    voyage->status = VOYAGE_DELIVERED;
}

int VOY_getStatus(VOY_Voyage *voyage) {
    return voyage->status;
}

void VOY_freeVoyage(VOY_Voyage *v) {
    free(v->object_name);
    free(v->destination);
    free(v->obj_filename);
}