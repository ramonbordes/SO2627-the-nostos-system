#ifndef _VOYAGE_H_
#define _VOYAGE_H_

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

VOY_Voyage VOY_initVoyage();

void VOY_activateVoyage(int id, char *object, char *destination, int reward, char *obj_filename, VOY_Voyage *voyage);
void VOY_deliverVoyage(char *obj_filename, VOY_Voyage *voyage);

void VOY_freeVoyage(VOY_Voyage *v);

#endif