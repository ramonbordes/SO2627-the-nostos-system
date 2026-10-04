/**
 * Procés Ithaca
 */
#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
////// senyals
#include <stdarg.h>
#include <signal.h>
#include <time.h>
////// threads
#include <pthread.h>

#include "../common/utils.h"
#include  "../lib/sphragis.h"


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
    int id;
} Voyage;

int alliberar = 0;

/**
 * @Purpose: Gestiona el senyal d'interrupció d'Ithaca.
 * @Parameters: Cap.
 * @Return: No retorna cap valor.
 */
void handleCtrlC() {
    print("Ithaca closes the harbor.\n");
    alliberar = 1;
}


/**
 * @Purpose: Carrega la configuració d'Ithaca des d'un fitxer.
 * @Parameters: filename = nom del fitxer; ithaca = estructura on es desa la
 *              configuració llegida.
 * @Return: No retorna cap valor.
 */
void carrega_config_ithaca(char *filename, Ithaca *ithaca) {
    int fd = open(filename, O_RDONLY);
    if (fd == -1) {
        perror("Error opening config file");
        return;
    }

    char *temp;

    ithaca->name = read_until(fd, '\r');

    ithaca->path = read_until(fd, '\r');

    ithaca->ip = read_until(fd, ' ');

    temp = read_until(fd, '\n');
    if (temp == NULL) {
        print("Error reading config file!\n");
    } else {
        ithaca->port = atoi(temp);
        free(temp);
    }

    close(fd);
}


/**
 * @Purpose: Llegeix els viatges d'un fitxer i els desa en un array.
 * @Parameters: filename = nom del fitxer; voyages = array de viatges llegits.
 * @Return: Nombre de viatges llegits.
 */
int carrega_viajes(char *filename, Voyage **voyages) {
    int fd = open(filename, O_RDONLY);
    if (fd == -1) {
        perror("Error opening voyages file");
        return 0;
    }

    int count = 0;
    
    //<OBJECT> <FILE> <DESTINATION> <REWARD>
    char *temp;

    while (1) {
        Voyage aux;
        temp = read_until(fd, ' ');
        if (temp == NULL) {
            break;
        } else {
            aux.object = temp;
            aux.file = read_until(fd, ' ');
            aux.destination = read_until(fd, ' ');
            temp = read_until(fd, '\n');
            if (temp == NULL) {
                print("Error reading voyages file!\n");
                break;
            } else {
                aux.reward = atoi(temp);
                free(temp);
            }
        
            *voyages = realloc(*voyages, (count + 1) * sizeof(Voyage));
            (*voyages)[count] = aux;
            count++;
        }
        
    }

    close(fd);

    return count;
}

/**
 * @Purpose: Inicia Ithaca, carrega la configuració i espera senyals.
 * @Parameters: argc = nombre d'arguments; argv = arguments de la línia
 *              d'ordres.
 * @Return: 0 si acaba correctament o 1 si els arguments no són vàlids.
 */
int main(int argc, char **argv) {
   
    if (argc != 3) {
        print("./ithaca <config.dat> <voyages.dat>\n");
        return(1);
    }

    char *config_filename = argv[1];
    char *voyages_filename = argv[2];

    int voyages_count = 0;
    
    // Ctrl+C
    signal(SIGINT, handleCtrlC);

    Ithaca ithaca;
    Voyage *voyages = NULL;

    carrega_config_ithaca(config_filename, &ithaca);
    voyages_count = carrega_viajes(voyages_filename, &voyages);

    
    char *buffer;
    asprintf(&buffer, "Ithaca initialized. %d voyages loaded.\n", voyages_count);
    print(buffer);
    free(buffer);

    asprintf(&buffer, "Waiting for Odysseus...\n");
    print(buffer);
    free(buffer);


    while (!alliberar) {
        pause();
    }
    
   
    
    //frees
    free(ithaca.name);
    free(ithaca.path);
    free(ithaca.ip);
    for (int i = 0; i < voyages_count; i++) {
        free(voyages[i].object);
        free(voyages[i].file);
        free(voyages[i].destination);
    }

    return(0);
}
