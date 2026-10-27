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
} Voyage;

// vars globals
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
 * Carrega la configuració d'Ithaca des d'un fitxer.
 * @param fd file descriptor del fitxer de config
 * @param ithaca estructura on es desa la configuració llegida.
 * @return 1 si tot ok, 0 altrament
 */
int carrega_config_ithaca(int fd, Ithaca *ithaca) {
    char *temp;
    char *aux;

    temp = UTILS_read_until(fd, '\n');
    ithaca->name = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_read_until(fd, '\n');
    ithaca->path = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_read_until(fd, ' ');
    ithaca->ip = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_read_until(fd, '\n');
    if (temp == NULL) {
        free(temp);
        return 0;
    }

    aux = UTILS_trimString(temp);
    free(temp);
    if (!UTILS_isInteger(aux)) {
        free(aux);
        return 0;
    }
    ithaca->port = atoi(aux);
    free(aux);

    return 1;
}


/**
 * Llegeix els viatges d'un fitxer i els desa en un array.
 * @param fd file descriptor del fitxer de viatges
 * @param voyages array de viatges llegits.
 * @param
 */
int carrega_viajes(int fd, Voyage **voyages) {
    *voyages = NULL;
    int count = 0;
    //<OBJECT> <FILE> <DESTINATION> <REWARD>
    char *temp;

    while (1) {
        Voyage aux;
        temp = UTILS_read_until(fd, ' ');
        if (temp == NULL) {
            break;
        } else {
            aux.object = temp;
            aux.file = UTILS_read_until(fd, ' ');
            aux.destination = UTILS_read_until(fd, ' ');
            temp = UTILS_read_until(fd, '\n');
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

    return count;
}

/**
 * @Purpose: Inicia Ithaca, carrega la configuració i espera senyals.
 * @Parameters: argc = nombre d'arguments; argv = arguments de la línia
 *              d'ordres.
 * @Return: 0 si acaba correctament o 1 si els arguments no són vàlids.
 */
int main(int argc, char **argv) {
    char *buffer;
    if (argc != 3) {
        asprintf(&buffer, "%s <config.dat> <voyages.dat>\n", argv[0]);
        print(buffer);
        free(buffer);
        return 1;
    }

    char *config_filename = argv[1];
    char *voyages_filename = argv[2];
    
    // Ctrl+C
    signal(SIGINT, handleCtrlC);

    Ithaca ithaca;
    Voyage *voyages = NULL;

    int fd = open(config_filename, O_RDONLY);
    if (fd < 0) {
        asprintf(&buffer, "Cannot open config file '%s'.\n", config_filename);
        print(buffer);
        free(buffer);
        return 1;
    }
    if (!carrega_config_ithaca(fd, &ithaca)) {
        asprintf(&buffer, "Error reading config file!\n");
        print(buffer);
        free(buffer);
        return 1;
    }
    close (fd);

    fd = open(voyages_filename, O_RDONLY);
    if (fd < 0) {
        asprintf(&buffer, "Cannot open config file '%s'.\n", config_filename);
        print(buffer);
        free(buffer);
        return 1;
    }
    int voyages_count = 0;
    voyages_count = carrega_viajes(fd, &voyages);
    close(fd);

    asprintf(&buffer, "Ithaca initialized. %d voyages loaded.\n", voyages_count);
    print(buffer);
    free(buffer);
    print("Waiting for Odysseus...\n");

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
    free(voyages);

    return(0);
}
