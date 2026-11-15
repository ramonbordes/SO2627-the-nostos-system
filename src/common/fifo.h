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


Fifo *FIFO_create(int positions);

int   FIFO_add(Fifo *f, char *odysseus_name, void *data);  

void *FIFO_pop(Fifo *f); 

int FIFO_remove(Fifo *f, char *odysseus_name);

int FIFO_isEmpty(Fifo *f);

int FIFO_isFull(Fifo *f);

int FIFO_destroy(Fifo *f);



int FIFO_exists(Fifo *f, char *odysseus_name);

#endif