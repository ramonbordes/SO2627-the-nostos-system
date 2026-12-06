/***********************************************
*
* @Purpose: Capçaleres del mòdul FIFO, cua d'espera que empra Island per fer esperar al port.
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef FIFO_H
#define FIFO_H

typedef struct {
    char *odysseus_name;
    void *data;            
} Barco;

typedef struct {
    Barco *vaixells;
    int size;
    int head;
    int tail;
    int count;
} Fifo;

/**
 * Crea una nova cua FIFO.
 * @param positions Número de posicions de la cua.
 * @return Un punter a la cua creada, o NULL si hi ha un error.
 */
Fifo *FIFO_create(int positions);

/**
 * Afegeix un element a la cua FIFO.
 * @param f punter a la cua
 * @param odysseus_name nom de l'Odysseus
 * @param data dades a afegir
 * @return 0 si s'ha afegit correctament, -1 en cas d'error
 */
int   FIFO_add(Fifo *f, char *odysseus_name, void *data);  

/**
 * Treu un element de la cua FIFO.
 * @param f punter a la cua
 * @return punter a les dades extretes o NULL en cas d'error
 */
void *FIFO_pop(Fifo *f); 

/**
 * Elimina un element del FIFO.
 * @param f punter al FIFO
 * @param odysseus_name nom de l'Odysseus a eliminar
 * @return 0 si s'ha eliminat correctament, -1 en cas d'error
 */
int FIFO_remove(Fifo *f, char *odysseus_name);

/**
 * Comprova si la cua FIFO està buida.
 * @param f punter a la cua
 * @return 1 si la cua està buida, 0 en cas contrari
 */
int FIFO_isEmpty(Fifo *f);

/**
 * Comprova si la cua FIFO està plena.
 * @param f punter a la cua
 * @return 1 si la cua està plena, 0 en cas contrari
 */
int FIFO_isFull(Fifo *f);

/**
 * Allibera la memòria ocupada per la cua FIFO.
 * @param f punter a la cua
 * @return 0 si s'ha alliberat correctament, -1 en cas d'error
 */
int FIFO_destroy(Fifo *f);


#endif