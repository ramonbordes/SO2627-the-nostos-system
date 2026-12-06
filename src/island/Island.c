/***********************************************
*
* @Purpose: Procés Island
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
////// senyals
#include <signal.h>
////// threads
#include <pthread.h>

#include <errno.h>

#include "fifo.h"

#include "../common/utils.h"
#include  "../lib/sphragis.h"
#include "../common/communication.h"

#include "../common/transfer.h"

#define MSG_APROACH         "\n>>> %s approaching %s.\n"
#define MSG_ENTER           ">>> %s entered the port.\n"                              
#define MSG_IS_FULL         ">>> Port full. %s waiting offshore in the FIFO queue.\n" 
#define MSG_DOCK            ">>> DOCKED sent to %s; he may enter the port.\n"         
#define MSG_BUY_FOOD        ">>> %s bought %d kg of %s.\n"                           
#define MSG_SELL_FOOD       ">>> %s sold %d kg of %s.\n"                              
#define MSG_BUY_MAP         ">>> %s bought the local map.\n"
#define MSG_LEFT            "\n>>> %s has left.\n"
#define MSG_DELIVERY_RQ     "\n>>> %s requests delivery of voyage %d.\n"
#define MSG_RECIEVING_OBJ   ">>> Receiving %s...\n"
#define MSG_OBJ_RECIEVED    ">>> Object received correctly.\n"
#define MSG_STAMPING        "\n>>> Stamping object with the glyph of %s...\n"
#define MSG_STAMPED_OK      ">>> Object stamped successfully.\n"
#define MSG_SEND_STAMPED    "\n>>> Sending stamped object to %s...\n"
#define MSG_TRANSFER_DONE   ">>> Transfer completed.\n"

#define CONNECTED 1
#define DISCONNECTED 2
#define WAITING 3



typedef struct {
    char name[100];  // Nom del producte.
    int amount;      // Quantitat disponible, en quilograms.
    int price;       // Preu en or per quilogram.
} Stock;

typedef struct {
    char *nom; // Nom de l'illa de destinació.
    char *ip;  // Adreça IPv4 de l'illa de destinació.
    int port;  // Port d'escolta de l'illa de destinació.
} Route;

typedef struct {
    char *nom;         // Nom de l'illa.
    char *files_dir;   // Directori dels objectes rebuts i segellats.
    char *ip;          // Adreça IPv4 on escoltar.
    int port;          // Port d'escolta.
    int capacitat_port; // Nombre màxim de vaixells amarrats.
    int total_routes;  // Nombre d'illes accessibles directament.
    Route *rutes;      // Rutes directes disponibles des d'aquesta illa.
} Island;



typedef struct {
    int client_fd;          // Socket de l'Odysseus connectat.
    char *name;             // Nom de l'Odysseus connectat.
    int estat;              // Estat de la connexió: CONNECTED, DISCONNECTED o WAITING.
    Stock *productes;       // Estoc compartit de l'illa.
    int total_productes;    // Nombre de productes de productes.
    Island *island;         // Illa gestionada per aquest procés.
    char *dir_fitxers;      // Directori dels fitxers intercanviats amb el client.
} OdysseusData;


// variables globals
int alliberar = 0;
int g_vaixells_al_port = 0;
int g_capacitat = 0;
Fifo *g_fifo = NULL;
pthread_t *g_fils = NULL;
int g_num_fils = 0;
char *g_stock_filename;

pthread_mutex_t mutex_fifo = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_market = PTHREAD_MUTEX_INITIALIZER;



/**
 * Llegeix els productes del fitxer d'estoc.
 * @param filename = nom del fitxer
 * @param productes = array de productes
 * @param total_productes = nombre de productes llegits
 * @return 1 si el fitxer s'ha llegit correctament o 0 si no es pot obrir o hi ha un error de lectura.
 */
int llegirFitxerStock(char *filename, Stock **productes, int *total_productes) {
    int fd_stock = open(filename, O_RDONLY);
    if (fd_stock == -1) {
        return 0;
    }

    *productes = NULL;
    *total_productes = 0;
    int mida = 0;
  
    while (1) {
        Stock aux;
        mida = (int)read(fd_stock, &aux, sizeof(Stock));
        if (mida == 0) break;
        if (mida < 0) {
            print("Error reading stock!\n");
            free(*productes);
            close(fd_stock);
            return 0;
        }
        if (mida < (int)sizeof(Stock)) {

            print("Error reading stock!_3\n");
            break;
        }
       
        *productes = realloc(*productes, (*total_productes + 1) * sizeof(Stock));
        (*productes)[*total_productes] = aux;
        (*total_productes)++;
        
    }
    close(fd_stock);
    return 1;

}

/**
 * Actualitza el fitxer d'estoc amb el producte especificat. 
 * @param producte = producte a actualitzar.
 * @return: No retorna cap valor.
 */
void editFitxerStock(Stock producte) {
    Stock aux;

    int fd_stock = open(g_stock_filename, O_RDWR);
    if (fd_stock == -1) {
        print("Error opening stock file.\n");
        return;
    }

    while (read(fd_stock, &aux, sizeof(Stock)) == sizeof(Stock)) {
        if (strcmp(aux.name, producte.name) == 0) {
            // tornar enrere fins al principi d'aquest producte
            lseek(fd_stock, -sizeof(Stock), SEEK_CUR);
            write(fd_stock, &producte, sizeof(Stock));
            break;
        }
    }

    close(fd_stock);
}

/** 
 * Actualitza la configuració de l'illa eliminant les rutes que no corresponen a illes conegudes. 
 * @param island = configuració de l'illa
 * @param island_comprovacio = illes conegudes que s'utilitzen per validar les rutes
 * @return: No retorna cap valor.
 */
void editIslandConfig(Island *island, SPHRAGIS_Island *island_comprovacio){

    for(int i = 0; i < island->total_routes; i++){
        int trobat = 0;
        for(int j = 0; j < island_comprovacio->known_island_count; j++){
            if (island_comprovacio->known_islands[j] == NULL) {
                continue;
            }
            if(strcmp(island->rutes[i].nom, island_comprovacio->known_islands[j]) == 0){
                trobat = 1;
                break;
            }
        }
        if(trobat == 0){
            free(island->rutes[i].nom);
            free(island->rutes[i].ip);
            for(int k = i; k < island->total_routes - 1; k++){
                island->rutes[k] = island->rutes[k + 1];
            }
            island->total_routes--;
            i--;
        }
    }
}
/**
 * Carrega la configuració d'una illa des d'un fitxer.
 * @param island_filename = nom del fitxer de configuració
 * @param island = estructura on es desa la configuració llegida
 * @return 1 si la configuració s'ha carregat correctament o 0 si no es pot obrir o hi ha un error de lectura.
 */
int loadIslandConfig(char *island_filename, Island *island) {
    
    int fd_island = open(island_filename, O_RDONLY);
    if (fd_island < 0) {
        return 0;
    }

    char *temp = UTILS_readUntil(fd_island, '\n');
    island->nom = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_readUntil(fd_island, '\n');
    island->files_dir = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_readUntil(fd_island, ' ');
    island->ip = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_readUntil(fd_island, '\n');
    char *aux = UTILS_trimString(temp);
    free(temp);
    if(aux == NULL){
        print("Error reading island file_port!\n");
    } else {
        island->port = atoi(aux);
        free(aux);
    }

    temp = UTILS_readUntil(fd_island, '\n');
    aux = UTILS_trimString(temp);
    free(temp);
    if (aux == NULL) {
        print("Error reading island file_cap!\n");
    } else {
        island->capacitat_port = atoi(aux);
        free(aux);
    }

    temp = UTILS_readUntil(fd_island, '\n'); //llegir ----ROUTES----
    free(temp);
    
    island->total_routes = 0;
    island->rutes = NULL;
    SPHRAGIS_Island island_comprovacio;

    island_comprovacio.name = strdup(island->nom);
    island_comprovacio.known_islands = NULL;
    island_comprovacio.known_island_count = 0;

    while (1) {
        Route r;
        temp = UTILS_readUntil(fd_island, '\n');
        if (temp == NULL) break;

        char *line = UTILS_trimString(temp);
        free(temp);
        if (line == NULL || line[0] == '\0') {
            free(line);
            continue;
        }
        int token_count;
        char **tokens = UTILS_splitString(line, &token_count, ' ');
        free(line);

        if (token_count != 3) {
            print("Error reading route. Skipping this route.\n");
            for (int i = 0; i < token_count; i++) free(tokens[i]);
            free(tokens);
            break;
        }

        r.nom = strdup(tokens[0]);
        r.ip = strdup(tokens[1]);
        if (UTILS_isInteger(tokens[2])) r.port = atoi(tokens[2]);
        else {
            print("Error reading route. Skipping this route.\n");
            for (int i = 0; i < token_count; i++) free(tokens[i]);
            free(tokens);
            break;
        }

        island->rutes = (Route *)realloc(island->rutes, (island->total_routes + 1) * sizeof(Route));
        island->rutes[island->total_routes] = r;
        island->total_routes++;

        island_comprovacio.known_islands = (char **)realloc(
            island_comprovacio.known_islands,
            (island_comprovacio.known_island_count + 1) * sizeof(char *)
        );
        island_comprovacio.known_islands[island_comprovacio.known_island_count] = strdup(r.nom);
        island_comprovacio.known_island_count++;

        for (int i = 0; i < token_count; i++) free(tokens[i]);
        free(tokens);

    }
    close(fd_island);
    
    if (SPHRAGIS_filter_island_configuration(&island_comprovacio) != island->total_routes) {
       editIslandConfig(island, &island_comprovacio);   
    }



    free(island_comprovacio.name);
    for (int i = 0; i < island_comprovacio.known_island_count; i++) {
        free(island_comprovacio.known_islands[i]);
    }
    free(island_comprovacio.known_islands);
    return 1;
}

/**
 * Gestiona el senyal d'interrupció i indica que el procés ha d'acabar.
 * @param: Cap.
 * @Return: No retorna cap valor.
 */
void handleCtrlC() {
    print("\nIsland closes its port.\n");
    alliberar = 1;
}

/**
 * Envia al client la llista de productes i el mapa.
 * @param client_fd = descriptor del client; 
 * @param productes = estoc disponible;
 * @param total_productes = nombre de productes.
 * @Return: No retorna cap valor.
 */
void llistarMarket(int client_fd, Stock *productes, int total_productes) {
    char *buffer;
    int index = 0;
    //Amb FLAGS 0x80: <Index>&<Total>&<Product>&<Amount>&<Price
    int total = 0;
    total = total_productes +1; // +1 per el mapa
    while (index < total_productes) {
        asprintf(&buffer, "%d&%d&%s&%d&%d", index+1, total,productes[index].name, productes[index].amount, productes[index].price);
        COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE, buffer);
        free(buffer);
        index++;
    }
    // per el mapa
    /*Island envia una trama per cada producte i una darrera entrada per al mapa. 
    index comença a 1 i Total indica el nombre total de respostes.*/
    asprintf(&buffer, "%d&%d&MAP&1&50", index + 1, total);
    COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE, buffer);
    free(buffer);
}

/**
 * Processa la compra d'un producte.
 * @param client_fd = descriptor del client; 
 * @param dades = producte i quantitat;
 * @param productes = estoc disponible; 
 * @param total_productes = nombre de productes;
 * @param odysseus_actual = nom de l'Odysseus.
 * @return: No retorna cap valor.
 */
void comprarProducte(int client_fd, char *dades, Stock *productes, int total_productes, char *odysseus_actual) {
    char *buffer;

    //<Product>&<Amount>
    int token_count;
    char **tokens = UTILS_splitString(dades, &token_count, '&');
    if (tokens == NULL || token_count != 2 || !UTILS_isInteger(tokens[1])) {
        UTILS_freeStrings(tokens, token_count);
        COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, "Invalid product or amount.");
        return;
    }
    char *producte = tokens[0];
    int quantitat = atoi(tokens[1]);

    //mirar que no sigui 0 o negatiu
    if (quantitat <= 0) {
        COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, "Invalid amount.");
        UTILS_freeStrings(tokens, token_count);
        return;
    }

    int trobat = 0;
    for (int i = 0; i < total_productes; i++) {
        if (strcasecmp(productes[i].name, producte) == 0 ) {
            trobat = 1;
            if (productes[i].amount >= quantitat) {
                productes[i].amount -= quantitat;
                editFitxerStock(productes[i]);
                asprintf(&buffer, "OK&%s&%d&%d", productes[i].name, quantitat, productes[i].price * quantitat);
                COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE, buffer);
                free(buffer);
                asprintf(&buffer, MSG_BUY_FOOD, odysseus_actual, quantitat, producte);
                print(buffer);
                free(buffer);
               
            } else {
                asprintf(&buffer, "Not enough stock for %s. Available: %d", producte, productes[i].amount);
                COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, buffer);
                free(buffer);
            }
            break;
        }
    }
    if (!trobat) {
        asprintf(&buffer, "Product %s not found.", producte);
        COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, buffer);
        free(buffer);
    }
    UTILS_freeStrings(tokens, token_count);
}


/**
 * Processa la compra del mapa de l'illa.
 * @param client_fd = descriptor del client; 
 * @param dades = dades de la compra;
 * @param island = configuració de l'illa; 
 * @param nom_odysseus = nom de l'Odysseus.
 * @return: No retorna cap valor.
 */
void comprarMapa(int client_fd, char *dades, Island *island, char *nom_odysseus) {
    char *buffer;
    if (!UTILS_isInteger(dades) || atoi(dades) != 1) {
        COMM_sendMessage(client_fd, COMM_BUY_MAP, COMM_RESPONSE_ERR, "Only BUY MAP 1 is allowed.");
        return;
    }
    if (island->total_routes == 0) {
        COMM_sendMessage(client_fd, COMM_BUY_MAP, COMM_RESPONSE, "OK&50&0");
    } else {
        for (int i = 0; i < island->total_routes; i++) {
            asprintf(&buffer, "OK&50&%d&%d&%s&%s&%d", i + 1, island->total_routes,
                     island->rutes[i].nom, island->rutes[i].ip, island->rutes[i].port);
            COMM_sendMessage(client_fd, COMM_BUY_MAP, COMM_RESPONSE, buffer);
            free(buffer);
        }
    }
    asprintf(&buffer, MSG_BUY_MAP, nom_odysseus);
    print(buffer);
    free(buffer);
}

/**
 * Desconnecta un Odysseus i gestiona el següent vaixell de la cua.
 * @param data = dades de l'Odysseus que surt del port.
 * @Return: No retorna cap valor.
 */
void sortirDelPort(OdysseusData *data){
    char *buffer;
    pthread_mutex_lock(&mutex_fifo);
    if (data->estat == CONNECTED && g_vaixells_al_port > 0) {
        g_vaixells_al_port --;
        asprintf(&buffer, MSG_LEFT, data->name);
        print(buffer);
        free(buffer);
        //teu el seguent de la fifo  si esta tot be fa el DOCKED
        OdysseusData *next_odysseus = FIFO_pop(g_fifo);
        if (next_odysseus != NULL) {
            next_odysseus->estat = CONNECTED;
            g_vaixells_al_port++;
            asprintf(&buffer, MSG_DOCK, next_odysseus->name);
            print(buffer);
            free(buffer);
            COMM_sendMessage(next_odysseus->client_fd, COMM_DOCK, COMM_RESPONSE, "DOCKED");
        }
    }else{
        // per si esta waiting i vol marxar o es desconecta
        if (data->estat == WAITING) {
            FIFO_remove(g_fifo, data->name);
            asprintf(&buffer, "%s ha marxat de la fifo\n", data->name);
            print(buffer);
            free(buffer);
        }
    }
    
    data->estat = DISCONNECTED;
    pthread_mutex_unlock(&mutex_fifo);

}

/**
 * Processa la venda d'un producte.
 * @param  client_fd = descriptor del client; 
 * @param dades = producte i quantitat;
 * @param productes = estoc disponible; 
 * @param total_productes = nombre de productes;
 * @param odysseus_actual = nom de l'Odysseus.
 * @Return: No retorna cap valor.
 */
void vendreProducte(int client_fd, char *dades, Stock *productes, int total_productes, char *odysseus_actual) {
    char *buffer;
    int token_count;
    char **tokens = UTILS_splitString(dades, &token_count, '&');
    if (tokens == NULL || token_count != 2 || !UTILS_isInteger(tokens[1])) {
        UTILS_freeStrings(tokens, token_count);
        COMM_sendMessage(client_fd, COMM_SELL, COMM_RESPONSE_ERR, "Invalid product or amount.");
        return;
    }
    char *producte = tokens[0];
    int quantitat = atoi(tokens[1]);
    int trobat = 0;
    if(quantitat <= 0) {
        asprintf(&buffer, "Invalid amount: %d", quantitat);
        COMM_sendMessage(client_fd, COMM_SELL, COMM_RESPONSE_ERR, buffer);
        free(buffer);
    }else{
        for(int i=0; i < total_productes && !trobat; i++) {
            if(strcasecmp(productes[i].name, producte) == 0) {
                productes[i].amount += quantitat;
                editFitxerStock(productes[i]);
                asprintf(&buffer, "OK&%s&%d&%d", productes[i].name, quantitat, productes[i].price * quantitat);
                COMM_sendMessage(client_fd, COMM_SELL, COMM_RESPONSE, buffer);
                free(buffer);
                asprintf(&buffer, MSG_SELL_FOOD, odysseus_actual, quantitat, producte);
                print(buffer);
                free(buffer);
                trobat = 1;
            }
        }
        if(trobat == 0) {
            asprintf(&buffer, "Product %s not found.", producte);
            COMM_sendMessage(client_fd, COMM_SELL, COMM_RESPONSE_ERR, buffer);
            free(buffer);
        }
    }
    UTILS_freeStrings(tokens, token_count);
}

/**
 * Processa la recepció d'un objecte.
 * @param data Dades de l'Odysseus que rep l'objecte.
 * @param voyage_id ID del viatge.
 * @param object_name Nom de l'objecte.
 * @return No retorna cap valor.
 */
void entregaObjecte(OdysseusData *data, int voyage_id, char *object_name) {
    char *buf;
    asprintf(&buf, MSG_DELIVERY_RQ, data->name, voyage_id);
    print(buf);
    free(buf);

    asprintf(&buf, MSG_RECIEVING_OBJ, object_name);
    print(buf);
    free(buf);

    // rep el fitxer
    char *filename = TRANSFER_recv(data->client_fd, data->dir_fitxers, TRANS_TAG_DELIVERY);
    if (filename == NULL) {
        COMM_sendMessage(data->client_fd, COMM_DELIVER, COMM_RESPONSE_ERR, "Delivery failed.");
        print(">>> Error recieving object.\n");
        return;
    }
    print(MSG_OBJ_RECIEVED);

    char *recv_path;
    asprintf(&recv_path, "%s/%s", data->dir_fitxers, filename);
    char *signed_path;
    asprintf(&signed_path, "%s/signed/%s", data->dir_fitxers, filename);// hardcodejat :)
    free(filename);

    asprintf(&buf, MSG_STAMPING, data->island->nom);//TODO?
    print(buf);
    free(buf);
    
    if (SPHRAGIS_sign_with_glyph(data->island->nom, recv_path, signed_path) != SPHRAGIS_OK) {   // Segella imatge
        COMM_sendMessage(data->client_fd, COMM_DELIVER, COMM_RESPONSE_ERR, "Cannot seal the object.");
        free(recv_path);
        free(signed_path);
        print(">>> Error stamping object.\n");
        return;
    }
    print(MSG_STAMPED_OK);

    asprintf(&buf, MSG_SEND_STAMPED, data->name);
    print(buf);
    free(buf);

    if (TRANSFER_send(data->client_fd, signed_path, TRANS_TAG_SIGNED, COMM_RESPONSE) == 0) {    // envia la imatge segellada
        COMM_sendMessage(data->client_fd, COMM_DELIVER, COMM_RESPONSE_ERR, "Signed transfer failed.");
        free(recv_path);
        free(signed_path);
        print(">>> Error transfering object.\n");
        return;
    }
    print(MSG_TRANSFER_DONE);

    COMM_sendMessage(data->client_fd, COMM_DELIVER, COMM_RESPONSE, "OK");
    
    free(signed_path);
    free(recv_path);
}

/**
 * Atén les peticions dels Odysseus.
 * @Parameters: arg = punter a les dades del client.
 * @Return: No retorna cap valor.
 */
void *atendreOdysseus(void *arg) {
    OdysseusData *odyseus_data = (OdysseusData *)arg;
    int client_fd = odyseus_data->client_fd;
    Stock *productes = odyseus_data->productes;
    COMM_Message msg_rebut;
    int sortir = 0;
    char *buffer;
   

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
            print("Communication error.\n");
            break;
        }

        pthread_mutex_lock(&mutex_fifo);
        int estat_odyseus = odyseus_data->estat;
        pthread_mutex_unlock(&mutex_fifo);

        int tok_count;
        char **tokens;

        switch (msg_rebut.type) {
            case COMM_DOCK:
                // mirar que estigui complerta la informacio
                if (odyseus_data->name == NULL)
                    odyseus_data->name = strndup((char *)msg_rebut.data, msg_rebut.data_len);

                asprintf(&buffer, MSG_APROACH, odyseus_data->name, odyseus_data->island->nom);
                print(buffer); 
                free(buffer);

                pthread_mutex_lock(&mutex_fifo);
                if (odyseus_data->estat != DISCONNECTED) {           
                    pthread_mutex_unlock(&mutex_fifo);
                    COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE_ERR, "Already docked or waiting.");
                    break;
                }
                
                if (g_vaixells_al_port >= g_capacitat) {
                    //no hauria de passar mai perque ja la hem dimencionat mes gran del que haruia
                    // hem fet 10 + capacitat_port perque no hi hagi overflow
                    if (FIFO_isFull(g_fifo) || FIFO_add(g_fifo, odyseus_data->name, odyseus_data) < 0) {
                        pthread_mutex_unlock(&mutex_fifo);
                        COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE_ERR, "Queue full.");
                        break;
                    }
                    odyseus_data->estat = WAITING;
                    COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE, "WAIT");
                    asprintf(&buffer, MSG_IS_FULL, odyseus_data->name);
                    print(buffer); 
                    free(buffer);
                } else {
                    g_vaixells_al_port++;
                    odyseus_data->estat = CONNECTED;
                    COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE, "DOCKED");
                    asprintf(&buffer, MSG_ENTER, odyseus_data->name);
                    print(buffer);
                    free(buffer);
                }
                pthread_mutex_unlock(&mutex_fifo);
                break;

            case COMM_LIST_MARKET:
                if(estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_market);
                    llistarMarket(client_fd, productes, odyseus_data->total_productes);
                    pthread_mutex_unlock(&mutex_market);
                }else{
                    print("Odysseus is not connected. Cannot list market.\n");
                    COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            
            case COMM_BUY:

                if(estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_market);
                    buffer = strndup((char *)msg_rebut.data, msg_rebut.data_len);
                    comprarProducte(client_fd, buffer, productes, odyseus_data->total_productes, odyseus_data->name);
                    free(buffer);
                    pthread_mutex_unlock(&mutex_market);
                }else{
                    print("Odysseus is not connected. Cannot buy product.\n");
                    COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            
            case COMM_SELL:
                if(estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_market);
                    buffer = strndup((char *)msg_rebut.data, msg_rebut.data_len);
                    vendreProducte(client_fd, buffer, productes, odyseus_data->total_productes, odyseus_data->name);
                    free(buffer);
                    pthread_mutex_unlock(&mutex_market);
                }else{
                    print("Odysseus is not connected. Cannot sell product.\n");
                    COMM_sendMessage(client_fd, COMM_SELL, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            
            case COMM_BUY_MAP:
                if(estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_market);
                    buffer = strndup((char *)msg_rebut.data, msg_rebut.data_len);
                    comprarMapa(client_fd, buffer, odyseus_data->island, odyseus_data->name);
                    free(buffer);
                    pthread_mutex_unlock(&mutex_market);
                }else{
                    print("Odysseus is not connected. Cannot buy map.\n");
                    COMM_sendMessage(client_fd, COMM_BUY_MAP, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;

            case COMM_DELIVER:
                if (estat_odyseus == CONNECTED) {
                    tokens = UTILS_splitString(msg_rebut.data, &tok_count, '&');
                    if (tok_count == 0 || tokens == NULL || tok_count != 2 || !UTILS_isInteger(tokens[0])) {
                        if (tokens != NULL) UTILS_freeStrings(tokens, tok_count);
                        COMM_sendMessage(client_fd, COMM_DELIVER, COMM_RESPONSE_ERR, "Invalid delivery data.");
                        break;
                    }
                    entregaObjecte(odyseus_data, atoi(tokens[0]), tokens[1]);
                    UTILS_freeStrings(tokens, tok_count);
                } else {
                    COMM_sendMessage(client_fd, COMM_DELIVER, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            
            case COMM_SAIL:
                if(estat_odyseus != DISCONNECTED) {
                    sortirDelPort(odyseus_data);
                    COMM_sendMessage(client_fd, COMM_SAIL, COMM_RESPONSE, "OK");
                    sortir = 1;
                }
                break;

            default:
                COMM_sendMessage(client_fd, 0x7F, COMM_RESPONSE_ERR, "INVALID_TYPE");
                asprintf(&buffer, "Received unknown message type: %d\n", msg_rebut.type);
                print(buffer);
                free(buffer);
                break;
        }
    }
    //  es desconecti un canviar per el seguent
    sortirDelPort(odyseus_data);
    close(client_fd);
    free(odyseus_data->name);
    free(odyseus_data);
    return NULL;
  
}

/**
 * Allibera la memòria de la configuració i l'estoc de l'illa.
 * @Parameters: island = configuració de l'illa; productes = estoc disponible.
 * @Return: No retorna cap valor.
 */
void alliberarIsland(Island *island, Stock *productes) {
    for (int i = 0; i < island->total_routes; i++) {
        free(island->rutes[i].nom);
        free(island->rutes[i].ip);
    }
    free(island->rutes);
    free(island->nom);
    free(island->files_dir);
    free(island->ip);
    free(productes);
}

/**
 * Inicia el procés de l'illa, carrega les dades i espera senyals.
 * @Parameters: argc = nombre d'arguments; argv = arguments de la línia
 *              d'ordres.
 * @Return: 0 si acaba correctament o 1 si els arguments no són vàlids.
 */
int main(int argc, char ** argv){
    char *buffer;
    fd_set current_sockets;
    int listenFD;
    if (argc != 3) {
        asprintf(&buffer, "%s <config.dat> <stock.db>\n", argv[0]);
        print(buffer);
        free(buffer);
        return(1);
    }
    // Si argc == 3 --> guarda els noms dels fitxers
    char *island_filename = argv[1];
    g_stock_filename = argv[2];

    // Ctrl+C
    signal(SIGINT, handleCtrlC);
    signal(SIGPIPE, SIG_IGN); // per a q read() / write() a un FD tancat retorni -1 en comptes de petar el programa

    Stock *productes = NULL;
 
    int total_productes = 0;
    
    if (llegirFitxerStock(g_stock_filename, &productes, &total_productes) == 0) {
        asprintf(&buffer, "Cannot open or read stock file '%s'.\n", g_stock_filename);
        print(buffer);
        free(buffer);
        return 1;
    }
    
    //load config island
    
    Island island;

    if (loadIslandConfig(island_filename, &island) == 0) {
        print("Cannot open island configuration file.\n");
        free(productes);
        return 1;
    }

    char *signed_files_dir;
    asprintf(&signed_files_dir, "%s/signed", island.files_dir);//hardocejat :)
    if (!UTILS_createDir(signed_files_dir)) {
        asprintf(&buffer, "Cannot create %s subdirectory for signed files.\n", signed_files_dir);
        free(signed_files_dir);
        free(productes);
        return 1;
    }
    free(signed_files_dir);

    asprintf(&buffer,"Island %s initialized.\n", island.nom);
    print(buffer);
    free(buffer);
    asprintf(&buffer, "Port capacity: %d %s.\n", island.capacitat_port, island.capacitat_port == 1 ? "ship" : "ships");
    print(buffer);
    free(buffer);
    asprintf(&buffer, "%d sea routes loaded.\n", island.total_routes);
    print(buffer);  
    free(buffer);
    asprintf(&buffer, "%d products available.\n", total_productes);       
    print(buffer);
    free(buffer);

    g_capacitat = island.capacitat_port;
    int max_connexions = island.capacitat_port + 10;
    g_fifo = FIFO_create(max_connexions);

    listenFD = COMM_openListenConn(island.ip, island.port, max_connexions);
    if (listenFD < 0) {
        FIFO_destroy(g_fifo);
        alliberarIsland(&island, productes);
        return 1;
    }
    
    // començar a escoltar connexions entrants
    while (!alliberar) {
        FD_ZERO(&current_sockets);
        FD_SET(listenFD, &current_sockets);
        // Make a copy because select is destructive
        

        // Wait for activity on any socket
        int activity = select(listenFD + 1, &current_sockets, NULL, NULL, NULL);

        if (activity < 0) {
            if (errno == EINTR && alliberar) {
                break;
            }
            if (errno == EINTR) {
                continue;
            }
            print("Error waiting for socket activity.\n");
            continue;
        }

        if (FD_ISSET(listenFD, &current_sockets)) {

            // Handle new client connection
            int clientFD = accept(listenFD, NULL, NULL);
            if (clientFD < 0) {
                print("Error accepting connection.\n");
                continue;
            }

            pthread_t client_thread;

            OdysseusData *odyseus_data = malloc(sizeof(OdysseusData));
            if (odyseus_data == NULL) {
                close(clientFD);
                print("Error allocating client data.\n");
                continue;
            }
            odyseus_data->client_fd = clientFD;
            odyseus_data->total_productes = total_productes;
            odyseus_data->productes = productes;
            odyseus_data->estat = DISCONNECTED;
            odyseus_data->island = &island;
            odyseus_data->name = NULL;
            odyseus_data->dir_fitxers = island.files_dir;

            if (pthread_create(&client_thread, NULL, atendreOdysseus, odyseus_data) != 0) {
                close(clientFD);
                free(odyseus_data);
                print("Error creating client thread.\n");
            } else {
                // guarda el fill en un array per despres poder-los alliberar quan hi ha el crtl C
                g_fils = realloc(g_fils, (g_num_fils + 1) * sizeof(pthread_t));
                g_fils[g_num_fils] = client_thread;
                g_num_fils++;
            }
        }
        
    }
    // alliberar els fils creats
    for (int i = 0; i < g_num_fils; i++) {
        pthread_join(g_fils[i], NULL);
    }
    free(g_fils);

    close(listenFD);
    FIFO_destroy(g_fifo);
    pthread_mutex_destroy(&mutex_fifo);
    pthread_mutex_destroy(&mutex_market);
    alliberarIsland(&island, productes);

    return 0;
}
