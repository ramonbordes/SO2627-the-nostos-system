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
#include <signal.h>
////// threads
#include <pthread.h>

#include <errno.h>

#include "../common/utils.h"
#include  "../lib/sphragis.h"
#include "../common/communication.h"

#define MAX_CONN 10

#define CONNECTION ">>> %s connected to Ithaca.\n"
#define LIST ">>> %s requested available voyages.\n"
#define VOYAGE ">>> Voyage %d assigned to %s.\n"
#define LEAVE_Ithaca ">>> %s has left Ithaca. Fair winds!\n"

#define CONNECTED 1
#define DISCONNECTED 2



/*typedef struct{
    char *odyseus_name;
    int status;
    int connected_before;
} Connection;*/
 ///TODO: mirar amb la retroacció si cal guardar més info de cada odysseus connectat

typedef struct {
    char *name;
    char *path;
    char *ip;
    int port;
   // Connection *connections;
} Ithaca;

typedef struct {
    char *object;
    char *file;
    char *destination;
    int reward;
    int assigned; 
} Voyage;


typedef struct {
    int client_fd;
    Voyage *voyages;
    int voyages_count;
} OdysseusData;

// vars globals
int alliberar = 0;
pthread_mutex_t mutex_voyages = PTHREAD_MUTEX_INITIALIZER;
int listen_fd = -1;
/**
 * @Purpose: Gestiona el senyal d'interrupció d'Ithaca.
 * @Parameters: Cap.
 * @Return: No retorna cap valor.
 */
void handleCtrlC() {
  
    print("\nIthaca closes the harbor.\n");
    close(listen_fd);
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
 * @param voyages_count nombre de viatges llegits.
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
            aux.assigned = 0; 
            *voyages = realloc(*voyages, (count + 1) * sizeof(Voyage));
            (*voyages)[count] = aux;
            count++;
        }
        
    }

    return count;
}

void llista_viajes(OdysseusData *dada) {
    char *buffer;
    int disponibles = 0;
    int index = 1;

    for (int i = 0; i < dada->voyages_count; i++) {
        if (dada->voyages[i].assigned == 0) {
            disponibles++;
        }
    }
    if(disponibles == 0) {
        COMM_sendMessage(dada->client_fd, COMM_LIST_VOYAGES, COMM_RESPONSE, "0");
        return;
    }else{
        for (int i = 0; i < dada->voyages_count; i++) {
            if (dada->voyages[i].assigned == 0) {
                asprintf(&buffer, "%d&%d&%d&%s&%s&%d",
                        index++, disponibles, i, dada->voyages[i].object,
                        dada->voyages[i].destination,
                        dada->voyages[i].reward);
                COMM_sendMessage(dada->client_fd, COMM_LIST_VOYAGES, COMM_RESPONSE, buffer);
                free(buffer);
            }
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

    if (dada->voyages[voyage_id].assigned == 1) {
        asprintf(&buffer, "Voyage ID %d is already assigned.\n", voyage_id);
        print(buffer);
        free(buffer);
        return;
    }

    dada->voyages[voyage_id].assigned = 1;

    asprintf(&buffer, VOYAGE, voyage_id, odyseus);
    print(buffer);
    free(buffer);

    asprintf(&buffer, "OK&%d&%s&%s&%d", voyage_id,
             dada->voyages[voyage_id].object,
             dada->voyages[voyage_id].destination,
             dada->voyages[voyage_id].reward);
    COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE, buffer);
    free(buffer);
}

/*
 * @Purpose: Reclama un viatge per a un Odysseus.
 * @Parameters: dada = punter a les dades de l'Odysseus.
 *              id_viatge = ID del viatge a reclamar.
 *              odyseus = nom de l'Odysseus que reclama el viatge.
 * @Return: No retorna cap valor.
 */
void claim_voyage(OdysseusData *dada, char *id_viatge, char *odyseus) {
    int voyage_id = atoi(id_viatge);
    char *buffer;

       
    ///TODO: Ithaca l’envia després de rebre i validar la imatge segellada.
    if ((voyage_id < 0 || voyage_id >= dada->voyages_count) && dada->voyages[voyage_id].assigned == 0) {
        asprintf(&buffer, "[DEBUG] Invalid voyage ID: %d\n", voyage_id);
        print(buffer);
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Invalid voyage ID.");
        free(buffer);
        return;
    }
    
    if (dada->voyages[voyage_id].assigned == 1 ) {
        ///TODO: enviar la recompensa
        asprintf(&buffer, "[DEBUG] Voyage ID %d claimed by %s.\n", voyage_id, odyseus);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "FALTA");
        return;
    }
}

/*
 * @Purpose: Atén les peticions d'Odysseus.
 * @Parameters: fd_client = descriptor del client.
 * @Return: No retorna cap valor.
 */
void *atendre_odysseus(void *arg) {
    OdysseusData *odyseus_data = (OdysseusData *)arg;
    int client_fd = odyseus_data->client_fd;
    int estat_odyseus = DISCONNECTED;
    COMM_Message msg_rebut;
    char *buffer;
    char *odyseus_actual = NULL;
    int sortir = 0;

    while (!sortir) {
        
        int bytes = COMM_recieveMsg(client_fd, &msg_rebut);
        if (bytes <= 0) {
            if (bytes == -1) {
                print("[debug] Communication error.\n");
            }
            break;
        }
        //procesar el missatge rebut
        printf("[debug] Received message: type=%02x, flags=%02x, data=%s\n", msg_rebut.type, msg_rebut.flags, msg_rebut.data);
        switch (msg_rebut.type) {
            case COMM_CONNECT:
                if (estat_odyseus == DISCONNECTED) {
                    free(odyseus_actual);
                    odyseus_actual = strndup((char *)msg_rebut.data, msg_rebut.data_len);

                    asprintf(&buffer, CONNECTION, odyseus_actual);
                    print(buffer);
                    free(buffer);

                    estat_odyseus = CONNECTED;
                    /// TODO: comprovar que no existeix cap odysseus amb el nom rebut
                    ///TODO: esperar al a retroaccio si es necessari 
                    
                    COMM_sendMessage(client_fd, COMM_CONNECT, COMM_RESPONSE, "OK");
                } else {
                    asprintf(&buffer, "Odysseus is already connected. Ignoring duplicate connection request.\n");
                    print(buffer);
                    free(buffer);
                }
                break;

            case COMM_LIST_VOYAGES:
                if (estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_voyages);
                    asprintf(&buffer, LIST, odyseus_actual);
                    print(buffer);
                    free(buffer);
                    llista_viajes(odyseus_data);
                    pthread_mutex_unlock(&mutex_voyages);
                } else {
                    COMM_sendMessage(client_fd, COMM_LIST_VOYAGES, COMM_RESPONSE_ERR, "Odysseus is not connected. Cannot list voyages.\n");
                    asprintf(&buffer, "[DEBUG] Odysseus is not connected. Cannot list voyages.\n");
                    print(buffer);
                    free(buffer);
                }
                break;

            case COMM_ACCEPT:
                if (estat_odyseus != DISCONNECTED) {
                    //es fa la comunicacio en aquesta funcio tambe
                    ///TODO: mutex per evitar que dos odysseus acceptin el mateix viatge alhora
                    pthread_mutex_lock(&mutex_voyages);
                    assignar_viatge(odyseus_data, (char *)msg_rebut.data, odyseus_actual);
                    estat_odyseus = CONNECTED;
                    pthread_mutex_unlock(&mutex_voyages);
                } else {
                    asprintf(&buffer, "[DEBUG] Odysseus is not connected. Cannot accept voyage.\n");
                    print(buffer);
                    free(buffer);
                    COMM_sendMessage(client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Odysseus is not connected.\n");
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
                    asprintf(&buffer, "[DEBUG] Odysseus is already disconnected. Ignoring duplicate disconnection request.\n");
                    print(buffer);
                    free(buffer);
                }
                break;
            case COMM_CLAIM:
                if(estat_odyseus != DISCONNECTED) {
                    claim_voyage(odyseus_data, (char *)msg_rebut.data, odyseus_actual);
                    asprintf(&buffer, "[DEBUG] Odysseus %s claimed a voyage.\n", odyseus_actual);
                    print(buffer);
                    free(buffer);
                } else {
                    asprintf(&buffer, "[DEBUG] Odysseus is not connected. Cannot claim voyage.\n");
                    print(buffer);
                    free(buffer);
                    COMM_sendMessage(client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Odysseus is not connected.\n");
                }
                break;
            default:
                COMM_sendMessage(client_fd, COMM_LIST_VOYAGES, COMM_RESPONSE_ERR, "Unknown message type.");
                asprintf(&buffer, "[DEBUG] Received unknown message type: %d\n", msg_rebut.type);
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
        asprintf(&buffer, "Cannot open voyages file '%s'.\n", voyages_filename);
        print(buffer);
        free(buffer);
        return 1;
    }
    int voyages_count = carrega_viajes(fd, &voyages);
    close(fd);


    asprintf(&buffer, "Ithaca initialized. %d voyages loaded.\n", voyages_count);
    print(buffer);
    free(buffer);
    print("Waiting for Odysseus...\n");

    // mirar conexions

   // passar el ip i port de la config 
    listen_fd = COM_openListenConn(ithaca.ip, ithaca.port, MAX_CONN);

    if (listen_fd < 0) {
        return 1;
    }


    // començar a escoltar connexions entrants
    while (!alliberar) {
        int clientFD = accept(listen_fd, NULL, NULL);
        
        if (clientFD < 0 ) {
            if (alliberar) {
                break;
            }
            print("Error waiting for socket activity.\n");
            continue;
        }

       
        OdysseusData *odyseus_data = malloc(sizeof(OdysseusData));
        odyseus_data->client_fd = clientFD;
        odyseus_data->voyages = voyages;
        odyseus_data->voyages_count = voyages_count;
        
        pthread_t client_thread;
        if (pthread_create(&client_thread, NULL, atendre_odysseus,odyseus_data) != 0) {
            close(clientFD);
            free(odyseus_data);
            print("Error creating client thread.\n");

        }
        
    }           

    //frees
    close(listen_fd);
 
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
