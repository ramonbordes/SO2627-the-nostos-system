/**
 * Ithaca
 */
#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
////// signals
#include <stdarg.h>
#include <signal.h>
#include <time.h>
////// threads
#include <pthread.h>
#include "utils.h"

/*El nom del servidor.
•
La ruta de la carpeta on es troben els arxius dels encàrrecs.
•
La IP on Ithaca escoltarà connexions en fases posteriors i el port associat.
Per exemple:
Ithaca
./objects
172.16.214.18 9001*/

typedef struct {
    char *name;
    char *path;
    char *ip;
    int port;
} Ithaca;

typedef struct {
    char *object;
    char *file;
    char *destination;
    int reward;
} Voyages;

/*
<OBJECT> <FILE> <DESTINATION> <REWARD>
Per exemple:
OdysseusBow ./obj/odysseus_bow.png Ismarus 1050
TridentOfPoseidon ./obj/trident_of_poseidon.png Scheria 1500
CircesWand ./obj/circes_wand.png Ogygia 1000
*/


int main(int argc, char **argv) {
    

    return(0);
}