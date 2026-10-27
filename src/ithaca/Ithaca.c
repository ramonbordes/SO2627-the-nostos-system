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

#include <errno.h>

#include "../common/utils.h"
#include  "../lib/sphragis.h"
#include "../common/communication.h"

#define ERR_CODE_SOCKET -1
#define ERR_ARGS "ERROR: The number of arguments is not 2."
#define ERR_SOCKET "ERROR: Could not create socket\n"
#define ERR_CONV_IP "ERROR: Could not convert IP address\n"
#define ERR_BIND "ERROR: Could not bind to port\n"
#define ERR_ACCEPT "ERROR accepting connection\n"
#define MAX_CONN 10
#define ERR_SLCT "Error waiting for connections\n"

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
fd_set current_sockets;
fd_set ready_sockets;
int listenFD;
int *conn = NULL;
int totalConnected = 0;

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
/*
 * @Purpose: Atén les peticions d'Odysseus.
 * @Parameters: fd_client = descriptor del client.
 * @Return: No retorna cap valor.
 */
void *atendre_odysseus(void *arg) {
    ///TODO: Implement the logic for handling Odysseus requests

    return NULL;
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
        free(ithaca.name);
        free(ithaca.path);
        free(ithaca.ip);
        return 1;
    }
    close (fd);

    fd = open(voyages_filename, O_RDONLY);
    if (fd < 0) {
        asprintf(&buffer, "Cannot open config file '%s'.\n", voyages_filename);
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

    // mirar conexions

   // passar el ip i port de la config 
    listenFD = COM_openListenConn(ithaca.ip, ithaca.port, MAX_CONN);

    if (listenFD < 0) {
        return 1;
    }

    // al principi no hi ha cap connexió    
    FD_ZERO(&current_sockets);
    FD_SET(listenFD, &current_sockets);

    // començar a escoltar connexions entrants
    while (!alliberar) {
        // Make a copy because select is destructive
        ready_sockets = current_sockets;

        // Wait for activity on any socket
        int activity = select(FD_SETSIZE, &ready_sockets, NULL, NULL, NULL);

        if (activity < 0 && errno != EINTR) {
            print("Error waiting for socket activity.\n");
            continue;
        }

        // Loop through all FDs
        for (int i = 3; i < FD_SETSIZE; i++) {
            if (FD_ISSET(i, &ready_sockets)) {

                // Handle new client connection
                if (i == listenFD) {

                    // Accept the client
                    int clientFD = accept(listenFD, NULL, NULL);
                    // Add new client to connection list
                    if (conn == NULL) {
                        conn = malloc(sizeof(int));
                    } else {
                        conn = realloc(conn, (totalConnected + 1) * sizeof(int));
                    }

                    conn[totalConnected] = clientFD;
                    totalConnected++;

                    // Add fd to the permanent set
                    FD_SET(clientFD, &current_sockets);
                    ///TODO: print a message indicating a new client has connected
                   
                    print("Odysseus connected.\n");

                }  else {
                    // Handle client message

                    pthread_t client_thread;
                    int *client_fd = malloc(sizeof(int));

                    *client_fd = i;

                    pthread_create(&client_thread, NULL, atendre_odysseus, client_fd);

                }
            }
        }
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
