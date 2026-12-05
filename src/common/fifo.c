#include "fifo.h"

#include <stdlib.h>
#include <string.h>

/**
 * Crea un FIFO amb un nombre de posicions especificat.
 * @param positions nombre de posicions del FIFO
 * @return punter al FIFO creat o NULL en cas d'error
 */
Fifo *FIFO_create(int positions) {
    if (positions <= 0) {
        return NULL;
    }

    Fifo *f = malloc(sizeof(*f));
    if (f == NULL) {
        return NULL;
    }

    f->vaixells = malloc((size_t) positions * sizeof(*f->vaixells));
    if (f->vaixells == NULL) {
        free(f);
        return NULL;
    }

    f->size = positions;
    f->head = 0;
    f->tail = 0;
    f->count = 0;
    return f;
}

/**
 * Afegeix un element al FIFO.
 * @param f punter al FIFO
 * @param odysseus_name nom de l'Odysseus
 * @param data dades a afegir
 * @return 0 si s'ha afegit correctament, -1 en cas d'error
 */
int FIFO_add(Fifo *f, char *odysseus_name, void *data) {
    if (f == NULL || odysseus_name == NULL || FIFO_isFull(f)) {
        return -1;
    }

    Barco *b = &f->vaixells[f->tail];
    b->odysseus_name = strdup(odysseus_name);
    if (b->odysseus_name == NULL) {
        return -1;
    }
    b->data = data;
    f->tail = (f->tail + 1) % f->size;
    f->count++;
    return 0;
}

/**
 * Treu un element del FIFO.
 * @param f punter al FIFO
 * @return punter a les dades extretes o NULL en cas d'error
 */
void *FIFO_pop(Fifo *f) {
    if (FIFO_isEmpty(f)) {
        return NULL;
    }

    Barco *b = &f->vaixells[f->head];
    void *data = b->data;
    free(b->odysseus_name);
    b->odysseus_name = NULL;
    b->data = NULL;
    f->head = (f->head + 1) % f->size;
    f->count--;
    return data;
}

/**
 * Comprova si un element existeix al FIFO.
 * @param f punter al FIFO
 * @param odysseus_name nom de l'Odysseus a buscar
 * @return 1 si l'element existeix, 0 en cas contrari
 */
int FIFO_exists(Fifo *f, char *odysseus_name) {
    if (f == NULL || odysseus_name == NULL || FIFO_isEmpty(f)) {
        return 0;
    }

    int index = f->head;
    for (int i = 0; i < f->count; i++) {
        if (f->vaixells[index].odysseus_name != NULL &&
            odysseus_name != NULL &&
            strcmp(f->vaixells[index].odysseus_name, odysseus_name) == 0) {
            return 1;
        }
        index = (index + 1) % f->size;
    }
    return 0;
}

/**
 * Elimina un element del FIFO.
 * @param f punter al FIFO
 * @param odysseus_name nom de l'Odysseus a eliminar
 * @return 0 si s'ha eliminat correctament, -1 en cas d'error
 */
int FIFO_remove(Fifo *f, char *odysseus_name) {
    if (f == NULL || odysseus_name == NULL || FIFO_isEmpty(f)) {
        return -1;
    }

    for (int i = 0; i < f->count; i++) {
        int index = (f->head + i) % f->size;
        if (f->vaixells[index].odysseus_name != NULL &&
            strcmp(f->vaixells[index].odysseus_name, odysseus_name) == 0) {

            free(f->vaixells[index].odysseus_name);   // alliberem el que traiem

            // mou la resta d'elements a l'esquerra
            for (int j = i; j < f->count - 1; j++) {
                int next_index = (f->head + j + 1) % f->size;
                f->vaixells[index] = f->vaixells[next_index];
                index = next_index;
            }
            f->vaixells[index].odysseus_name = NULL;  // l'última posició queda buida
            f->vaixells[index].data = NULL;
            f->tail = (f->tail - 1 + f->size) % f->size;
            f->count--;
            return 0;
        }
    }
    return -1;
}

/**
 * Comprova si el FIFO està buit.
 * @param f punter al FIFO
 * @return 1 si el FIFO està buit, 0 en cas contrari
 */
int FIFO_isEmpty(Fifo *f) {
    return f == NULL || f->count == 0;
}

/**
 * Comprova si el FIFO està ple.
 * @param f punter al FIFO
 * @return 1 si el FIFO està ple, 0 en cas contrari
 */
int FIFO_isFull(Fifo *f) {
    return f != NULL && f->count == f->size;
}

/**
 * Allibera la memòria ocupada pel FIFO.
 * @param f punter al FIFO
 * @return 0 si s'ha alliberat correctament, -1 en cas d'error
 */
int FIFO_destroy(Fifo *f) {
    if (f == NULL) {
        return -1;
    }
    for (int i = 0; i < f->count; i++) {
        int index = (f->head + i) % f->size;
        free(f->vaixells[index].odysseus_name);
    }
    free(f->vaixells);
    free(f);
    return 0;
}