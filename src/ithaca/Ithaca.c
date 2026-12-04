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
#include <signal.h>
#include <pthread.h>
#include <sys/socket.h>

#include <errno.h>
#include <sys/wait.h>
#include "../common/utils.h"
#include "../lib/sphragis.h"
#include "../common/communication.h"
#include "../common/transfer.h"
#define MAX_CONN 10

#define MSG_CONNECTED       ">>> %s connected to Ithaca.\n"
#define MSG_LIST_RQ         ">>> %s requested available voyages.\n"
#define MSG_VOYAGE_ASSIGNED ">>> Voyage %d assigned to %s.\n"
#define MSG_ODYSSEUS_LEFT   ">>> %s has left Ithaca. Fair winds!\n"
#define MSG_SENDING_OBJ     ">>> Sending %s to %s...\n"
#define MSG_OBJ_SENT        ">>> Object transferred successfully.\n"
#define MSG_CLAIM_VOYAGE    ">>> %s claims voyage %d.\n"
#define MSG_RECV_STAMPED    ">>> Receiving stamped %s...\n"
#define MSG_OBJ_RECV_OK     ">>> Object received correctly.\n"
#define MSG_GLYPH_OK        ">>> Glyph of %s verified.\n"
#define MSG_VOYAGE_DONE     ">>> Voyage %d completed by %s.\n"
#define MSG_REWARD_GRANT    ">>> Reward granted: %d gold.\n"

//estats odyseus
#define CONNECTED 1
#define DISCONNECTED 2

//estats viatge
#define ESTAT_NO_ASSIGNAT 0
#define ESTAT_ASSIGNAT 1
#define ESTAT_COMPLETAT 2
#define ESTAT_FALLIT 3 

//nom del fitxer de registre de viatges
#define FITXER_REGISTRE "voyages_log.txt"

typedef struct {
    char *name;       // nom d'Ithaca
    char *path;       // directori on es guarden els objectes 
    char *ip;         // ip on Ithaca listens for connections
    int port;         // port on Ithaca listens for connections
} Ithaca;

typedef struct {
    char *object;           // nom de l'objecte a transferir
    char *file;             // nom del fitxer a transferir
    char *destination;      // nom de l'illa on ha d'anar l'objecte
    int reward;             // recompensa 
    int estat;              //  0 = no assignat, 1 = assignat, 2 = completat, 3 = fallit
    char *odysseus;         // nom de l'Odysseus que té assignat el viatge
} Voyage;


typedef struct {    
    int client_fd;              // descriptor del client
    Voyage *voyages;            // array de viatges disponibles
    int voyages_count;          // nombre total de viatges
    int viatge_assigned;        // 1 si hi ha un viatge assignat, 0 altrament
    int id_voyage_assigned;     // id del viatge assignat
    char *path;                 // directori dels objectes
    char *dir_claims;           // directori on es guarden les trames segellades rebudes
} OdysseusData;

// vars globals
int alliberar = 0;
pthread_mutex_t mutex_voyages = PTHREAD_MUTEX_INITIALIZER;
int listen_fd = -1;
pthread_t *g_fils = NULL;
int g_num_fils = 0;

char *connected_names[MAX_CONN] = {NULL};



/**
 * @Purpose: Comprova si un nom d'Odysseus ja està connectat.
 * @Parameters: name = nom a comprovar.
 * @Return: 1 si el nom està connectat o 0 si no ho està.
 */
int name_is_connected(char *name) {
    for (int i = 0; i < MAX_CONN; i++) {
        if (connected_names[i] != NULL && strcmp(connected_names[i], name) == 0) {
            return 1;
        }
    }
    return 0;
}

/**
 * @Purpose: Afegeix un nom d'Odysseus a la llista de connectats.
 * @Parameters: name = nom de l'Odysseus.
 * @Return: 1 si s'ha afegit correctament o 0 si no hi ha espai o memòria.
 */
int add_connected_name(char *name) {
    for (int i = 0; i < MAX_CONN; i++) {
        if (connected_names[i] == NULL) {
            connected_names[i] = strdup(name);
            return connected_names[i] != NULL;
        }
    }
    return 0;
}

/**
 * @Purpose: Elimina un nom d'Odysseus de la llista de connectats.
 * @Parameters: name = nom de l'Odysseus a eliminar.
 * @Return: No retorna cap valor.
 */
void remove_connected_name(char *name) {
    for (int i = 0; i < MAX_CONN; i++) {
        if (connected_names[i] != NULL && strcmp(connected_names[i], name) == 0) {
            free(connected_names[i]);
            connected_names[i] = NULL;
            return;
        }
    }
}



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
 * @return nombre de viatges llegits.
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
            free(aux.object);
            free(aux.file);
            free(aux.destination);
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
            aux.estat = 0;
            aux.odysseus = NULL;
            *voyages = realloc(*voyages, (count + 1) * sizeof(Voyage));
            (*voyages)[count] = aux;
            count++;
        }
        
    }

    return count;
}

/**
 * @Purpose: Allibera l'array de viatges.
 * @Parameters: voyages = array de viatges; count = nombre de viatges.
 * @Return: No retorna cap valor.
 */
void allibera_viatges(Voyage *voyages, int count) {
    for (int i = 0; i < count; i++) {
        free(voyages[i].object);
        free(voyages[i].file);
        free(voyages[i].destination);
        free(voyages[i].odysseus);
    }
    free(voyages);
}

/**
 * @Purpose: Envia a l'Odysseus la llista de viatges disponibles.
 * @Parameters: dada = dades de l'Odysseus i els viatges.
 * @Return: No retorna cap valor.
 */
void llista_viajes(OdysseusData *dada) {
    char *buffer;
    int disponibles = 0;
    int index = 1;
    // comptar quants viatges disponibles hi ha
    for (int i = 0; i < dada->voyages_count; i++) {
        if (dada->voyages[i].estat == 0) {
            disponibles++;
        }
    }
    if (disponibles == 0) {
        COMM_sendMessage(dada->client_fd, COMM_LIST_VOYAGES, COMM_RESPONSE, "0");
    }else{
        // enviar un missatge per cada viatge disponible
        for (int i = 0; i < dada->voyages_count; i++) {
            if (dada->voyages[i].estat == 0) {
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

/**
 * @Purpose: Afegeix un viatge i el seu estat al fitxer de registre.
 * @Parameters: id = identificador del viatge; odysseus = nom de l'Odysseus;
 *              estat = estat del viatge.
 * @Return: No retorna cap valor.
 */
void registrar_viatge(int id, char *odysseus, int estat) {
    int fd = open(FITXER_REGISTRE, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) {
        print("Error opening voyages_log.txt for writing.\n");
        return;
    }
    char *buffer;
    //rescriure la linea amb el format: <ID>&<Odysseus>&<ESTAT>\n
    asprintf(&buffer, "%d&%s&%d\n", id, odysseus, estat);
    write(fd, buffer, strlen(buffer));
    free(buffer);
    close(fd);
}

/**
 * @Purpose: Assigna un viatge disponible a un Odysseus.
 * @Parameters: dada = dades de l'Odysseus i els viatges; dades = identificador
 *              del viatge rebut; odyseus = nom de l'Odysseus.
 * @Return: 1 si l'assignació és correcta o 0 si no és vàlida.
 */
int assignar_viatge(OdysseusData *dada, char *dades, char *odyseus) {
   
    char *buffer;
    //mirar que siguiu un enter
    if (!UTILS_isInteger(dades)) {
        COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Invalid voyage ID.");
        return -1;
    }

    int voyage_id = atoi(dades);
    //mirar si el viatge es valid
    if (voyage_id < 0 || voyage_id >= dada->voyages_count) {
        asprintf(&buffer, "[DEBUG] Invalid voyage ID: %d\n", voyage_id);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Invalid voyage ID.");
        return -1;
    }
    //mirar si el viatge ja ha estat assignat a un altre odyseus
    if (dada->voyages[voyage_id].estat != ESTAT_NO_ASSIGNAT) {
        asprintf(&buffer, "[DEBUG] Voyage ID %d is already assigned.\n", voyage_id);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Voyage is already assigned.");
        return -1;
    }
    // mirar si el odyseus ja te un viatge assignat
    if (dada->viatge_assigned == ESTAT_ASSIGNAT) {
        asprintf(&buffer, "[DEBUG] Odysseus %s already has an assigned voyage.\n", odyseus);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Odysseus already has an assigned voyage.");
        return -1;
    }
    
    //assignar el viatge a l'odyseus
    dada->viatge_assigned = 1;
    dada->id_voyage_assigned = voyage_id;
    dada->voyages[voyage_id].estat = ESTAT_ASSIGNAT;
    free(dada->voyages[voyage_id].odysseus);
    dada->voyages[voyage_id].odysseus = strdup(odyseus);
    registrar_viatge(voyage_id, odyseus, ESTAT_ASSIGNAT);

    asprintf(&buffer, MSG_VOYAGE_ASSIGNED, voyage_id, odyseus);
    print(buffer);
    free(buffer);

    // OK&<VoyageID>&<Object>&<Destination>&<Reward>
    asprintf(&buffer, "OK&%d&%s&%s&%d", voyage_id, dada->voyages[voyage_id].object,dada->voyages[voyage_id].destination, dada->voyages[voyage_id].reward);
    COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE, buffer);
    free(buffer);
    return voyage_id;
}

/**
 * @Purpose: Envia l'objecte del viatge a l'Odysseus (transferència OBJECT).
 * @Parameters: dada = dades de l'Odysseus; voyage_id = viatge assignat.
 * @Return: No retorna cap valor.
 */
void envia_objecte(OdysseusData *dada, int voyage_id) {
    pthread_mutex_lock(&mutex_voyages);
    char *nom_fitxer = strdup(dada->voyages[voyage_id].file);
    char *nom_objecte = strdup(dada->voyages[voyage_id].object);
    char *nom_odysseus = strdup(dada->voyages[voyage_id].odysseus);
    pthread_mutex_unlock(&mutex_voyages);

    char *buf;
    asprintf(&buf, MSG_SENDING_OBJ, nom_objecte, nom_odysseus);
    print(buf);
    free(buf);

    char *full_path;
    asprintf(&full_path, "%s/%s", dada->path, nom);
    if (!TRANSFER_send(dada->client_fd, full_path, "OBJECT", COMM_RESPONSE)) {
        print(">>> [!] Object transfer failed.\n");
        free(full_path);
        free(nom);
    }
    print(MSG_OBJ_SENT);
    
    free(path);
    free(nom_fitxer);
    free(nom_objecte);
    free(nom_odysseus);
}


/**
 * @Purpose: Gestiona un CLAIM: rep la imatge segellada, la valida i respon.
 *           Primer es rep el fitxer (l'Odysseus l'envia sempre després del CLAIM)
 *           i després es decideix la resposta.
 * @Parameters: dada = dades de l'Odysseus; dades = VoyageID rebut;
 *              odyseus = nom de l'Odysseus.
 * @Return: No retorna cap valor.
 */
void claim_voyage(OdysseusData *dada, char *dades, char *odyseus) {
    char *buffer;

    // rep la imatge segellada
    char *filename = TRANSFER_recv(dada->client_fd, dada->dir_claims, TRANS_TAG_CLAIM);
    if (filename == NULL) {
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Sealed object transfer failed.");
        return;
    }

    // valida l'identificador de viatge
    if (!UTILS_isInteger(dades)) {
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Invalid voyage ID.");
        free(filename);
        return;
    }
    int voyage_id = atoi(dades);

    pthread_mutex_lock(&mutex_voyages);
    if (voyage_id < 0 || voyage_id >= dada->voyages_count ||
        dada->voyages[voyage_id].estat != ESTAT_ASSIGNAT ||
        dada->voyages[voyage_id].odysseus == NULL ||
        strcmp(dada->voyages[voyage_id].odysseus, odyseus) != 0) {
        pthread_mutex_unlock(&mutex_voyages);
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Voyage not assigned to this Odysseus.");
        free(filename);
        return;
    }
    Voyage *v = &dada->voyages[voyage_id];

    // compara el nom base (per compatibilitat si voyages.dat inclou subdirectoris com ./obj/...)
    char *slash = strrchr(v->file, '/');
    char *expected_name = (slash != NULL) ? slash + 1 : v->file;
    if (strcmp(filename, expected_name) != 0) {
        pthread_mutex_unlock(&mutex_voyages);
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Object does not match the voyage.");
        free(filename);
        return;
    }

    // comprova el glif sobre la ruta completa dins dir_claims
    char *full_path;
    asprintf(&full_path, "%s/%s", dada->dir_claims, filename);
    int has_glyph = SPHRAGIS_has_glyph(v->destination, full_path);
    free(full_path);
    free(filename);

    if (has_glyph != 1) {
        pthread_mutex_unlock(&mutex_voyages);
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Invalid or missing glyph for the destination island.");
        return;
    }

    // tanca el viatge i envia la recompensa
    v->estat = ESTAT_COMPLETAT;
    registrar_viatge(voyage_id, odyseus, ESTAT_COMPLETAT);
    dada->viatge_assigned = 0;
    dada->id_voyage_assigned = -1;
    int reward = v->reward;
    pthread_mutex_unlock(&mutex_voyages);

    asprintf(&buffer, "OK&%d", reward); //OK&<Reward>
    COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE, buffer);
    free(buffer);
}

/**
 * @Purpose: Atén les peticions d'Odysseus.
 * @Parameters: arg = punter a les dades del client.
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

   while (!sortir && !alliberar) {

        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(client_fd, &fds);
        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        int activitat = select(client_fd + 1, &fds, NULL, NULL, &timeout);
        if (activitat < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (activitat == 0) continue;  

        int bytes = COMM_recieveMsg(client_fd, &msg_rebut);
     
        if (bytes <= 0) {
            if (bytes == -1) {
                print("[debug] Communication error.\n");
            }
            break;
        }
        //procesar el missatge rebut
        asprintf(&buffer, "[debug] Received message: type=%02x, flags=%02x, data=%s\n", msg_rebut.type, msg_rebut.flags, msg_rebut.data);
        print(buffer);
        free(buffer);
        
        switch (msg_rebut.type) {
            case COMM_CONNECT:
                if (estat_odyseus == DISCONNECTED) {
                    free(odyseus_actual);
                    odyseus_actual = strndup((char *)msg_rebut.data, msg_rebut.data_len);

                    pthread_mutex_lock(&mutex_voyages);
                    int duplicate_name = name_is_connected(odyseus_actual);
                    if (!duplicate_name) {
                        add_connected_name(odyseus_actual);
                        for (int i = 0; i < odyseus_data->voyages_count; i++) {
                            Voyage *v = &odyseus_data->voyages[i];
                            if (v->estat == ESTAT_ASSIGNAT && v->odysseus != NULL && strcmp(v->odysseus, odyseus_actual) == 0) {
                                odyseus_data->viatge_assigned = 1;
                                odyseus_data->id_voyage_assigned = i;
                                break;
                            }
                        }
                    }
                    pthread_mutex_unlock(&mutex_voyages);

                    if (duplicate_name) {
                        COMM_sendMessage(client_fd, COMM_CONNECT, COMM_RESPONSE_ERR, "Odysseus name already in use.");
                        free(odyseus_actual);
                        odyseus_actual = NULL;   // important: així al final no esborres el nom de l'altre
                        break;
                    }

                    asprintf(&buffer, MSG_CONNECTED, odyseus_actual);
                    print(buffer);
                    free(buffer);

                    estat_odyseus = CONNECTED;
                    COMM_sendMessage(client_fd, COMM_CONNECT, COMM_RESPONSE, "OK");
                } else {
                    asprintf(&buffer, "Odysseus is already connected. Ignoring duplicate connection request.\n");
                    print(buffer);
                    free(buffer);
                    COMM_sendMessage(client_fd, COMM_CONNECT, COMM_RESPONSE_ERR, "Odysseus is already connected.");
                }
                break;

            case COMM_LIST_VOYAGES:
                if (estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_voyages);

                    if (odyseus_data->viatge_assigned == 1) {
                        int id = odyseus_data->id_voyage_assigned;
                        registrar_viatge(id, odyseus_actual, ESTAT_FALLIT);   
                        odyseus_data->voyages[id].estat = ESTAT_NO_ASSIGNAT; 
                        free(odyseus_data->voyages[id].odysseus);
                        odyseus_data->voyages[id].odysseus = NULL;

                        odyseus_data->viatge_assigned = 0;
                        odyseus_data->id_voyage_assigned = -1;
                    }

                    asprintf(&buffer, MSG_LIST_RQ, odyseus_actual);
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
                if (estat_odyseus == CONNECTED) {
                   pthread_mutex_lock(&mutex_voyages);
                    int id = assignar_viatge(odyseus_data, (char *)msg_rebut.data, odyseus_actual);
                    pthread_mutex_unlock(&mutex_voyages);
                    // despres del accept enviem el objecte
                    if (id >= 0) {
                        envia_objecte(odyseus_data, id);
                    }
                } else {
                    print("[DEBUG] Odysseus is not connected. Cannot accept voyage.\n");
                    COMM_sendMessage(client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Odysseus is not connected.");
                }
               
                
                break;

            case COMM_DISCONNECT:
                if (estat_odyseus != DISCONNECTED) {
                    asprintf(&buffer, MSG_ODYSSEUS_LEFT, odyseus_actual);
                    print(buffer);
                    free(buffer);
                    COMM_sendMessage(client_fd, COMM_DISCONNECT, COMM_RESPONSE, "OK");
                    estat_odyseus = DISCONNECTED;
                    sortir = 1;
                } else {
                    asprintf(&buffer, "[DEBUG] Odysseus is already disconnected. Ignoring duplicate disconnection request.\n");
                    print(buffer);
                    free(buffer);
                    COMM_sendMessage(client_fd, COMM_DISCONNECT, COMM_RESPONSE_ERR, "Odysseus is not connected.");
                }
                break;
            case COMM_CLAIM:
                if (estat_odyseus == CONNECTED) {
                    claim_voyage(odyseus_data, (char *)msg_rebut.data, odyseus_actual);
                } else {
                    asprintf(&buffer, "[DEBUG] Odysseus is not connected. Cannot claim voyage.\n");
                    print(buffer);
                    free(buffer);
                    COMM_sendMessage(client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Odysseus is not connected.\n");
                }
                break;
            default:
                COMM_sendMessage(client_fd, 0x7F, COMM_RESPONSE_ERR, "Unknown message type.");
                asprintf(&buffer, "[DEBUG] Received unknown message type: %d\n", msg_rebut.type);
                print(buffer);
                free(buffer);
                break;
        }
    }
    close(client_fd);
    if (odyseus_actual != NULL) {
        pthread_mutex_lock(&mutex_voyages);
        remove_connected_name(odyseus_actual);
        pthread_mutex_unlock(&mutex_voyages);
    }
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
        free(ithaca.name);
        free(ithaca.path);
        free(ithaca.ip);
        return 1;
    }
    int voyages_count = carrega_viajes(fd, &voyages);
    close(fd);


    asprintf(&buffer, "Ithaca initialized. %d voyages loaded.\n", voyages_count);
    print(buffer);
    free(buffer);
    print("Waiting for Odysseus...\n");

    // crear directori claims
    char *dir_claims;
    asprintf(&dir_claims, "%s/claims", ithaca.path);
    UTILS_crea_directori(dir_claims);

   // passar el ip i port de la config 
    listen_fd = COMM_openListenConn(ithaca.ip, ithaca.port, MAX_CONN);

    if (listen_fd < 0) {
        free(ithaca.name);
        free(ithaca.path);
        free(ithaca.ip);
        free(dir_claims);
        allibera_viatges(voyages, voyages_count);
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
        odyseus_data->viatge_assigned = 0;
        odyseus_data->id_voyage_assigned = -1;
        odyseus_data->path = ithaca.path;
        odyseus_data->dir_claims = dir_claims;
        
        pthread_t client_thread;
        if (pthread_create(&client_thread, NULL, atendre_odysseus, odyseus_data) != 0) {
            close(clientFD);
            free(odyseus_data);
            print("Error creating client thread.\n");
        } else {
            g_fils = realloc(g_fils, (g_num_fils + 1) * sizeof(pthread_t));
            g_fils[g_num_fils] = client_thread;
            g_num_fils++;
        }
        
    }           
    //tencar els fils
    for (int i = 0; i < g_num_fils; i++) {
        pthread_join(g_fils[i], NULL);
    }
    free(g_fils);

    //frees
 
    free(ithaca.name);
    free(ithaca.path);
    free(ithaca.ip);
    free(dir_claims);
    allibera_viatges(voyages, voyages_count);

    for (int i = 0; i < MAX_CONN; i++) {
        free(connected_names[i]);
    }

    return(0);
}
