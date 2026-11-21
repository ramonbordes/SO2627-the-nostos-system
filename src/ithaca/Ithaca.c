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

#include <sys/stat.h>
#include <sys/socket.h>

#include <errno.h>

#include "../common/utils.h"
#include  "../lib/sphragis.h"
#include "../common/communication.h"
#include "../common/md5sum.h"

#define MAX_CONN 10

#define CONNECTION ">>> %s connected to Ithaca.\n"
#define LIST ">>> %s requested available voyages.\n"
#define VOYAGE ">>> Voyage %d assigned to %s.\n"
#define LEAVE_Ithaca ">>> %s has left Ithaca. Fair winds!\n"

//estats odyseus
#define CONNECTED 1
#define DISCONNECTED 2

//estats viatge
#define ESTAT_NO_ASSIGNAT 0
#define ESTAT_ASSIGNAT 1
#define ESTAT_COMPLETAT 2
#define ESTAT_FALLIT 3 


// defines per el missatge de transferència d'objectes
#define COMM_FILE_HEADER 0x20
#define COMM_FILE_DATA   0x21
#define COMM_FILE_READY  0x22
#define FLAGS_FILE_OK    0x80
#define FLAGS_FILE_ERR   0xC0
#define FLAGS_FILE_DATA  0xA0
#define MIDA_BLOC 253

/// TODO: etiqueta que fa servir l'Odysseus quan envia la imatge segellada a Ithaca
#define TAG_IMATGE_CLAIM "SIGNED"

//nom del fitxer de registre de viatges
#define FITXER_REGISTRE "voyages_log.txt"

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
    int estat; //  0 = no assignat, 1 = assignat, 2 = completat, 3 = fallit
    char *odysseus;
} Voyage;


typedef struct {
    int client_fd;
    Voyage *voyages;
    int voyages_count;
    int viatge_assigned;
    int id_voyage_assigned;
    char *path; 
} OdysseusData;

// vars globals
int alliberar = 0;
pthread_mutex_t mutex_voyages = PTHREAD_MUTEX_INITIALIZER;
int listen_fd = -1;
pthread_t *g_fils = NULL;
int g_num_fils = 0;

char *connected_names[MAX_CONN] = {NULL};


/**
 * @Purpose: Envia un objecte de viatge a l'Odysseus.
 * @Parameters: client_fd = descriptor del client; dir = directori dels objectes;
 *              v = dades del viatge.
 * @Return: 1 si la transferència acaba correctament o 0 si falla.
 */
int envia_objecte(int client_fd, char *dir, Voyage *v) {
    char *path, *buffer;
    COMM_Message msg;

    asprintf(&path, "%s/%s", dir, v->file);

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        asprintf(&buffer, "Cannot open object file '%s'.\n", path);
        print(buffer);
        free(buffer);
        free(path);
        return 0;
    }

    struct stat st;
    fstat(fd, &st);
    long mida = st.st_size;

    char *md5 = calcula_md5(path);
    free(path);
    if (md5 == NULL) {
        print("[DEBUG] Error computing MD5.\n");
        close(fd);
        return 0;
    }

    // OBJECT&<FileName>&<FileSize>&<MD5SUM>
    asprintf(&buffer, "OBJECT&%s&%ld&%s", v->file, mida, md5);
    COMM_sendMessage(client_fd, COMM_FILE_HEADER, FLAGS_FILE_ERR, buffer);
    free(buffer);
    free(md5);

    // esperem READY
    if (COMM_recieveMsg(client_fd, &msg) <= 0) {
        close(fd);
        return 0;
    }
    
    if (msg.type != COMM_FILE_READY || msg.flags != FLAGS_FILE_OK) {
        print("[DEBUG] Odysseus rejected the object header.\n");
        close(fd);
        return 0;
    }

    // enviar N trames de 253 bytes 
    char bloc[MIDA_BLOC];
    long enviats = 0;
    while (enviats < mida) {
        int a_llegir = (mida - enviats < MIDA_BLOC) ? (mida - enviats) : MIDA_BLOC;
        int llegits = 0, n;
        while (llegits < a_llegir && (n = read(fd, bloc + llegits, a_llegir - llegits)) > 0) {
            llegits += n;
        }
        if (llegits <= 0) break;

        COMM_sendMessage(client_fd, COMM_FILE_DATA, FLAGS_FILE_DATA, bloc);
        enviats += llegits;
    }
    close(fd);

    // esperem ACK final
    if (COMM_recieveMsg(client_fd, &msg) <= 0) {
        return 0;
    }
    /// TODO: ajusta al format de l'ACK de l'enunciat (OK / error d'MD5)
    if (msg.flags == COMM_RESPONSE_ERR) {
        print("[DEBUG] Odysseus reported a corrupted transfer.\n");
        return 0;
    }

    print("[DEBUG] Object transferred successfully.\n");
    return 1;
}

char *rep_fitxer(int fd, char *dir, char *prefix, char *tag_esperat, char **nom_out) {
    COMM_Message msg;
    char *path = NULL;

    if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_HEADER) return NULL;

    char *dades = strndup((char *)msg.data, msg.data_len);
    char *save;
    char *tag    = strtok_r(dades, "&", &save);
    char *nom    = strtok_r(NULL, "&", &save);
    char *mida_s = strtok_r(NULL, "&", &save);
    char *md5    = strtok_r(NULL, "&", &save);

    if (tag == NULL || strcmp(tag, tag_esperat) != 0 || nom == NULL ||
        mida_s == NULL || !UTILS_isInteger(mida_s) || md5 == NULL) {
        COMM_sendMessage(fd, COMM_FILE_READY, FLAGS_FILE_ERR, "Invalid file header.");
        free(dades);
        return NULL;
    }
    long mida = atol(mida_s);

    asprintf(&path, "%s/%s%s", dir, prefix, nom);
    int out = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) {
        COMM_sendMessage(fd, COMM_FILE_READY, FLAGS_FILE_ERR, "Cannot create file.");
        free(dades);
        free(path);
        return NULL;
    }

    COMM_sendMessage(fd, COMM_FILE_READY, FLAGS_FILE_OK, "READY");

    long rebuts = 0;
    while (rebuts < mida) {
        if (COMM_recieveMsg(fd, &msg) <= 0 || msg.type != COMM_FILE_DATA) break;
        write(out, msg.data, msg.data_len);
        rebuts += msg.data_len;
    }
    close(out);

    char *md5_calc = (rebuts == mida) ? calcula_md5(path) : NULL;
    int ok = md5_calc != NULL && strcmp(md5_calc, md5) == 0;
    free(md5_calc);

    // TODO: tipus/flags de l'ACK segons l'enunciat
    COMM_sendMessage(fd, COMM_FILE_DATA, ok ? FLAGS_FILE_OK : FLAGS_FILE_ERR, ok ? "OK" : "MD5 mismatch");

    if (!ok) {
        unlink(path);
        free(path);
        free(dades);
        return NULL;
    }
    *nom_out = strdup(nom);
    free(dades);
    return path;
}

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
        return 0;
    }

    int voyage_id = atoi(dades);
    //mirar si el viatge es valid
    if (voyage_id < 0 || voyage_id >= dada->voyages_count) {
        asprintf(&buffer, "Invalid voyage ID: %d\n", voyage_id);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Invalid voyage ID.");
        return 0;
    }
    //mirar si el viatge ja ha estat assignat a un altre odyseus
    if (dada->voyages[voyage_id].estat != 0) {
        asprintf(&buffer, "Voyage ID %d is already assigned.\n", voyage_id);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Voyage is already assigned.");
        return 0;
    }
    // mirar si el odyseus ja te un viatge assignat
    if (dada->viatge_assigned == ESTAT_ASSIGNAT) {
        asprintf(&buffer, "Odysseus %s already has an assigned voyage.\n", odyseus);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Odysseus already has an assigned voyage.");
        return 0;
    }
    
    //assignar el viatge a l'odyseus
    dada->viatge_assigned = 1;
    dada->id_voyage_assigned = voyage_id;
    dada->voyages[voyage_id].estat = ESTAT_ASSIGNAT;
    free(dada->voyages[voyage_id].odysseus);
    dada->voyages[voyage_id].odysseus = strdup(odyseus);
    registrar_viatge(voyage_id, odyseus, ESTAT_ASSIGNAT);

    asprintf(&buffer, VOYAGE, voyage_id, odyseus);
    print(buffer);
    free(buffer);

    asprintf(&buffer, "OK&%d&%s&%s&%d", voyage_id, dada->voyages[voyage_id].object,dada->voyages[voyage_id].destination, dada->voyages[voyage_id].reward);
    COMM_sendMessage(dada->client_fd, COMM_ACCEPT, COMM_RESPONSE, buffer);
    free(buffer);
    return 1;
}
/**
 * @Purpose: Valida un viatge per a un Odysseus.
 * @Parameters: dada = punter a les dades de l'Odysseus.
 *              id_viatge = ID del viatge a validar.
 *              odyseus = nom de l'Odysseus que valida el viatge.
 * @Return: Retorna l'ID del viatge si és vàlid, o -1 si no ho és.
 */
int valida_voyage(OdysseusData *dada, char *id_viatge, char *odyseus) {
    char *buffer;

    if (!UTILS_isInteger(id_viatge)) {
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Invalid voyage ID.");
        return -1;
    }
    int voyage_id = atoi(id_viatge);
    // comprovar que el viatge és vàlid i que està assignat a l'Odysseus correcte
    if (voyage_id < 0 || voyage_id >= dada->voyages_count || dada->voyages[voyage_id].estat != ESTAT_ASSIGNAT 
        || dada->voyages[voyage_id].odysseus == NULL ||
        strcmp(dada->voyages[voyage_id].odysseus, odyseus) != 0) {
        asprintf(&buffer, "[DEBUG] Invalid claim of voyage %d by %s\n", voyage_id, odyseus);
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Invalid voyage ID.");
        return -1;
    }

    
    // marcar el viatge com a completat i registrar-ho
    dada->voyages[voyage_id].estat = ESTAT_COMPLETAT;
    registrar_viatge(voyage_id, odyseus, ESTAT_COMPLETAT);
    dada->viatge_assigned = 0;
    dada->id_voyage_assigned = -1;

    asprintf(&buffer, "OK&%d", dada->voyages[voyage_id].reward);
    COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE, buffer);
    free(buffer);
    return voyage_id;
}

void claim_voyage(OdysseusData *dada, int voyage_id, char *odyseus) {
    Voyage *v = &dada->voyages[voyage_id];
    char *buffer;
    char *nom_rebut = NULL;

    // rebre la imatge segellada (prefix sealed_ per no trepitjar l'original)
    char *path = rep_fitxer(dada->client_fd, dada->path, "sealed_", TAG_IMATGE_CLAIM, &nom_rebut);
    if (path == NULL) {
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Sealed object transfer failed.");
        return;
    }

    // ha de ser l'objecte d'aquesta missió
    if (strcmp(nom_rebut, v->file) != 0) {
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Object does not match the voyage.");
        free(path);
        free(nom_rebut);
        return;
    }

    // ha de portar el glif de l'illa de destinació
    if (SPHRAGIS_has_glyph(v->destination, path) != 1) {
        char *illa = SPHRAGIS_identify_glyph(path);  
        asprintf(&buffer, "[DEBUG] Expected glyph of %s, found: %s\n", v->destination, illa != NULL ? illa : "none");
        print(buffer);
        free(buffer);
        COMM_sendMessage(dada->client_fd, COMM_CLAIM, COMM_RESPONSE_ERR, "Invalid or missing glyph for the destination island.");
        free(path);
        free(nom_rebut);
        return;
    }
    free(path);
    free(nom_rebut);

    // tancar el viatge 
    pthread_mutex_lock(&mutex_voyages);
    v->estat = ESTAT_COMPLETAT;
    registrar_viatge(voyage_id, odyseus, ESTAT_COMPLETAT);
    dada->viatge_assigned = 0;
    dada->id_voyage_assigned = -1;
    int reward = v->reward;
    pthread_mutex_unlock(&mutex_voyages);

    asprintf(&buffer, "OK&%d", reward);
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

                    asprintf(&buffer, CONNECTION, odyseus_actual);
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
                if (estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_voyages);
                    int ok = assignar_viatge(odyseus_data, (char *)msg_rebut.data, odyseus_actual);
                    Voyage *v = ok ? &odyseus_data->voyages[odyseus_data->id_voyage_assigned] : NULL;
                    pthread_mutex_unlock(&mutex_voyages);

                    if (ok) {
                        envia_objecte(client_fd, odyseus_data->path, v);
                    }
                } else {
                    print("[DEBUG] Odysseus is not connected. Cannot accept voyage.\n");
                    COMM_sendMessage(client_fd, COMM_ACCEPT, COMM_RESPONSE_ERR, "Odysseus is not connected.");
                }
               
                
                break;

            case COMM_DISCONNECT:
                if (estat_odyseus != DISCONNECTED) {
                    asprintf(&buffer, LEAVE_Ithaca, odyseus_actual);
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
                    pthread_mutex_lock(&mutex_voyages);
                    int id = valida_voyage(odyseus_data, (char *)msg_rebut.data, odyseus_actual);
                    pthread_mutex_unlock(&mutex_voyages);
                    if (id >= 0) {
                        claim_voyage(odyseus_data, id, odyseus_actual);
                    }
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

    // mirar conexions

   // passar el ip i port de la config 
    listen_fd = COM_openListenConn(ithaca.ip, ithaca.port, MAX_CONN);

    if (listen_fd < 0) {
        free(ithaca.name);
        free(ithaca.path);
        free(ithaca.ip);
        for (int i = 0; i < voyages_count; i++) {
            free(voyages[i].object);
            free(voyages[i].file);
            free(voyages[i].destination);
        }
        free(voyages);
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
    close(listen_fd);
 
    free(ithaca.name);
    free(ithaca.path);
    free(ithaca.ip);
    for (int i = 0; i < voyages_count; i++) {
        free(voyages[i].object);
        free(voyages[i].file);
        free(voyages[i].destination);
        free(voyages[i].odysseus);
    }
    free(voyages);
    for (int i = 0; i < MAX_CONN; i++) {
        free(connected_names[i]);
    }

    return(0);
}
