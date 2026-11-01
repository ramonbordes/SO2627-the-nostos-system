/**
 * Procés Ithaca
 */
#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/socket.h>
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

#define CONNECTION ">>> %s connected to Ithaca.\n"
#define LIST ">>> %s requested available voyages.\n"
#define VOYAGE ">>> Voyage %d assigned to %s.\n"
#define LEAVE_Ithaca ">>> %s has left Ithaca. Fair winds!\n"

#define CONNECTED 1
#define DISCONNECTED 2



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


typedef struct {
    int client_fd;
    int estat_odyseus;
    int *assigned_voyages;
    Voyage *voyages;
    int voyages_count;
    pthread_mutex_t *mutex;
} OdysseusData;

// vars globals
int alliberar = 0;
fd_set current_sockets;
fd_set ready_sockets;
int listenFD;
int totalConnected = 0;
int *conn = NULL; // Array to store connected client file descriptors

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


void envia_missatge(int client_fd, int tipus, char *dades, int flags) {
    COMM_Message msg;
    int len = strlen(dades);
    memset(&msg, 0, sizeof(msg));
    if (len > (int)sizeof(msg.data) - 1) len = sizeof(msg.data) - 1;
    msg.type = tipus;
    msg.flags = flags;
    msg.data_len = len;
    asprintf(&msg.data, "%s", dades);
    write(client_fd, &msg, sizeof(msg));
}

void llista_viajes(OdysseusData *dada) {
    char *buffer;
    int disponibles = 0;
    int index = 0;

    for (int i = 0; i < dada->voyages_count; i++) {
        if (dada->assigned_voyages[i] == 0) {
            disponibles++;
        }
    }

    for (int i = 0; i < dada->voyages_count; i++) {
        if (dada->assigned_voyages[i] == 0) {
            asprintf(&buffer, "%d&%d&%d&%s&%s&%d",
                     index++, disponibles, i, dada->voyages[i].object,
                     dada->voyages[i].destination,
                     dada->voyages[i].reward);
            envia_missatge(dada->client_fd, COMM_LIST_VOYAGES, buffer, 0);
            free(buffer);
        }
    }
}

void assignar_viatge(OdysseusData *dada, char *dades, char *odyseus) {
    int voyage_id = atoi(dades);
    char *buffer;

    if (voyage_id < 0 || voyage_id >= dada->voyages_count) {
        asprintf(&buffer, "Invalid voyage ID: %d\n", voyage_id);
        print(buffer);
        free(buffer);
        return;
    }

    if (dada->assigned_voyages[voyage_id] == 1) {
        asprintf(&buffer, "Voyage ID %d is already assigned.\n", voyage_id);
        print(buffer);
        free(buffer);
        return;
    }

    dada->assigned_voyages[voyage_id] = 1;
    pthread_mutex_unlock(dada->mutex);

    asprintf(&buffer, VOYAGE, voyage_id, odyseus);
    print(buffer);
    free(buffer);

    asprintf(&buffer, "OK&<%d>&<%s>&<%s>&<%d>", voyage_id,
             dada->voyages[voyage_id].object,
             dada->voyages[voyage_id].destination,
             dada->voyages[voyage_id].reward);
    envia_missatge(dada->client_fd, COMM_ACCEPT, buffer, 0);
    free(buffer);
}

/*
 * @Purpose: Atén les peticions d'Odysseus.
 * @Parameters: fd_client = descriptor del client.
 * @Return: No retorna cap valor.
 */
void *atendre_odysseus(void *arg) {
    OdysseusData *odyseus_data = (OdysseusData *)arg;
    int client_fd = odyseus_data->client_fd;
    int estat_odyseus = odyseus_data->estat_odyseus;
    COMM_Message msg_rebut;
    char *buffer;
    char *odyseus_actual = NULL;
    int sortir = 0;

    while (!sortir && !alliberar &&
           read(client_fd, &msg_rebut, sizeof(COMM_Message)) > 0) {
        // Process the received message

        switch (msg_rebut.type) {
            case COMM_CONNECT:
                if (estat_odyseus == DISCONNECTED) {
                    free(odyseus_actual);
                    odyseus_actual = strndup((char *)msg_rebut.data,
                                             msg_rebut.data_len);
                    asprintf(&buffer, CONNECTION, odyseus_actual);
                    print(buffer);
                    free(buffer);
                    estat_odyseus = CONNECTED;
                    envia_missatge(client_fd, COMM_ACCEPT, "OK", 0);
                } else {
                    asprintf(&buffer, "Odysseus is already connected. Ignoring duplicate connection request.\n");
                    print(buffer);
                    free(buffer);
                }
                break;

            case COMM_LIST_VOYAGES:
                if (estat_odyseus == CONNECTED) {
                    asprintf(&buffer, LIST, odyseus_actual);
                    print(buffer);
                    free(buffer);
                    llista_viajes(odyseus_data);
                } else {
                    asprintf(&buffer, "Odysseus is not connected. Cannot list voyages.\n");
                    print(buffer);
                    free(buffer);
                }
                break;

            case COMM_ACCEPT:
                if (estat_odyseus != DISCONNECTED) {
                    assignar_viatge(odyseus_data, (char *)msg_rebut.data, odyseus_actual);
                    estat_odyseus = CONNECTED;
                } else {
                    envia_missatge(client_fd, COMM_ACCEPT,
                                   "Odysseus is not connected.", COMM_ERROR);
                }
                break;

            case COMM_DISCONNECT:
                if (estat_odyseus != DISCONNECTED) {
                    asprintf(&buffer, LEAVE_Ithaca, odyseus_actual);
                    print(buffer);
                    free(buffer);
                    estat_odyseus = DISCONNECTED;
                    sortir = 1;
                } else {
                    asprintf(&buffer, "Odysseus is already disconnected. Ignoring duplicate disconnection request.\n");
                    print(buffer);
                    free(buffer);
                }
                break;

            default:
                asprintf(&buffer, "Received unknown message type: %d\n", msg_rebut.type);
                print(buffer);
                free(buffer);
                break;
        }
    }
    close(client_fd);
    free(odyseus_actual);
    free(odyseus_data);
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

    // creem el array de viatges assignats
    int assigned_voyages[voyages_count];
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

    for (int i = 0; i < voyages_count; i++) {
        assigned_voyages[i] = 0; // Inicialitzar tots els viatges com no assignats
    }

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

                    pthread_t client_thread;
                    OdysseusData *odyseus_data = malloc(sizeof(OdysseusData));
                    odyseus_data->client_fd = clientFD;
                    odyseus_data->estat_odyseus = DISCONNECTED;
                    odyseus_data->assigned_voyages = assigned_voyages;
                    odyseus_data->voyages = voyages;
                    odyseus_data->voyages_count = voyages_count;
                    odyseus_data->mutex = &mutex;
                    if (pthread_create(&client_thread, NULL, atendre_odysseus,
                                       odyseus_data) != 0) {
                        close(clientFD);
                        free(odyseus_data);
                        print("Error creating client thread.\n");
                        continue;
                    }
                    //pthread_detach(client_thread);

                    ///TODO: print a message indicating a new client has connected

                }
            }
        }
    }

    //frees
    close(listenFD);
    pthread_mutex_destroy(&mutex);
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
