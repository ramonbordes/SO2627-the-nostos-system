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
} Voyages;

int alliberar = 0;

void handleSIGINT() {
    print("Ithaca closes the harbor.\n");
    alliberar = 1;
}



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

int carrega_viajes(char *filename, Voyages **voyages) {
    int fd = open(filename, O_RDONLY);
    if (fd == -1) {
        perror("Error opening voyages file");
        return 0;
    }

    int count = 0;
    
    //<OBJECT> <FILE> <DESTINATION> <REWARD>
    char *temp;

    while (1) {
        Voyages aux;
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
        
            *voyages = realloc(*voyages, (count + 1) * sizeof(Voyages));
            (*voyages)[count] = aux;
            count++;
        }
        
    }

    close(fd);

    return count;
}

void kctrlc() {
    print("\nIsland closes its port.\n");
    alliberar = 1;
}

void ksighandler(int signum) {
    switch (signum) {
        case SIGINT:
            kctrlc();
            break;
        default:
            print("[WARNING] SIGNAL no gestionada.\n");
            signal(signum, ksighandler);
            break;
    } 
}

int main(int argc, char **argv) {
   
    if (argc != 3) {
        print("./ithaca <config.dat> <voyages.dat>\n");
        return(1);
    }

    char *config_filename = argv[1];
    char *voyages_filename = argv[2];

    int voyages_count = 0;
    
    for(int i = 1; i < NSIG; i++) {
        if (i != SIGKILL && i != SIGSTOP) signal(i, ksighandler); 
    }

    Ithaca ithaca;
    Voyages *voyages = NULL;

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
