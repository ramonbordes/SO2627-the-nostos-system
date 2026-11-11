/**
 * procés Island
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
#include "../common/fifo.h"


#define MSG_APROACH ">>> %s approaching %s.\n"
#define MSG_ENTER     ">>> %s entered the port.\n"                              
#define MSG_IS_FULL   ">>> Port full. %s waiting offshore in the FIFO queue.\n" 
#define MSG_DOCK      ">>> DOCKED sent to %s; he may enter the port.\n"         
#define MSG_BUY_FOOD  ">>> %s bought %d kg of %s.\n"                           
#define MSG_SELL_FOOD ">>> %s sold %d kg of %s.\n"                              
#define MSG_BUY_MAP ">>> %s bought the local map.\n"
#define CONNECTED 1
#define DISCONNECTED 2
#define WAITING 3


typedef struct {
    char name[100];  // nom del producte
    int amount;  // en quilograms
    int price;  // expressat en or per quilogram   
} Stock;

typedef struct {
    char *nom;
    char *ip;
    int port;
} Route;

typedef struct {
    char *nom;  // nom de l'illa
    char *ruta; 
    char *ip;
    int port;
    int capacitat_port;
    int total_routes;
    Route *rutes; // matriu d'identificadors de les illes navegables directament
} Island;

typedef struct {
    int client_fd;
    int fd_stock;
    Stock *productes;
    int total_productes;
    char *name;
    int estat_odyseus; // CONNECTED  DISCONNECTED WAITING
    Island *island;
    int *actual_odysseus;
    int max_odysseus;
    Fifo *fifo;
}OdysseusData;

// variables globals
int alliberar = 0;

pthread_mutex_t mutex_fifo = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t mutex_market = PTHREAD_MUTEX_INITIALIZER;

/**
 * @Purpose: Llegeix els productes del fitxer d'estoc.
 * @Parameters: filename = nom del fitxer; productes = array de productes;
 *              total_productes = nombre de productes llegits.
 * @Return: 1 si el fitxer s'ha llegit correctament o 0 si no es pot obrir
 *          o hi ha un error de lectura.
 */
int llegir_fitxer_stock(char *filename, Stock **productes, int *total_productes, int *fd_stock) {
    *fd_stock = open(filename, O_RDONLY);
    if (*fd_stock == -1) {
        return 0;
    }

    *productes = NULL;
    *total_productes = 0;
    int mida = 0;
  
    while (1) {
        Stock aux;
        mida = (int)read(*fd_stock, &aux, sizeof(Stock));
        if (mida == 0) break;
        if (mida < 0) {
            print("Error reading stock!\n");
            free(*productes);
            close(*fd_stock);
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
    // no el tenquem perque aixi es podra anar acutalitzant amb les vendes i compres
    return 1;
}

/**
 * @Purpose: Elimina les rutes que no corresponen a illes conegudes.
 * @Parameters: island = configuració de l'illa; island_comprovacio = illes
 *              conegudes que s'utilitzen per validar les rutes.
 * @Return: No retorna cap valor.
 */
void  edit_island_config(Island *island, SPHRAGIS_Island *island_comprovacio){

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
 * @Purpose: Carrega la configuració d'una illa des d'un fitxer.
 * @Parameters: island_filename = nom del fitxer de configuració; island =
 *              estructura on es desa la configuració llegida.
 * @Return: 1 si la configuració s'ha carregat o 0 si no es pot obrir.
 */
int load_island_config(char *island_filename, Island *island) {
    
    int fd_island = open(island_filename, O_RDONLY);
    if (fd_island < 0) {
        return 0;
    }

    char *temp = UTILS_read_until(fd_island, '\n');
    island->nom = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_read_until(fd_island, '\n');
    island->ruta = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_read_until(fd_island, ' ');
    island->ip = UTILS_trimString(temp);
    free(temp);

    temp = UTILS_read_until(fd_island, '\n');
    char *aux = UTILS_trimString(temp);
    free(temp);
    if(aux == NULL){
        print("Error reading island file_port!\n");
    } else {
        island->port = atoi(aux);
        free(aux);
    }

    temp = UTILS_read_until(fd_island, '\n');
    aux = UTILS_trimString(temp);
    free(temp);
    if (aux == NULL) {
        print("Error reading island file_cap!\n");
    } else {
        island->capacitat_port = atoi(aux);
        free(aux);
    }

    temp = UTILS_read_until(fd_island, '\n'); //llegir ----ROUTES----
    free(temp);
    
    island->total_routes = 0;
    island->rutes = NULL;
    SPHRAGIS_Island island_comprovacio;

    island_comprovacio.name = strdup(island->nom);
    island_comprovacio.known_islands = NULL;
    island_comprovacio.known_island_count = 0;

    while (1) {
        Route r;
        temp = UTILS_read_until(fd_island, '\n');
        if (temp == NULL) break;

        char *line = UTILS_trimString(temp);
        free(temp);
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
       edit_island_config(island, &island_comprovacio);   
    }



    free(island_comprovacio.name);
    for (int i = 0; i < island_comprovacio.known_island_count; i++) {
        free(island_comprovacio.known_islands[i]);
    }
    free(island_comprovacio.known_islands);
    return 1;
}

/**
 * @Purpose: Gestiona el senyal d'interrupció i indica que el procés ha d'acabar.
 * @Parameters: Cap.
 * @Return: No retorna cap valor.
 */
void handleCtrlC() {
    print("\nIsland closes its port.\n");
    alliberar = 1;
    ///TODO:comprobar que funioni el crtl C
}

void llistar_market(int client_fd, Stock *productes, int total_productes) {
    char *buffer;
    int index = 0;
    //Amb FLAGS 0x80: <Index>&<Total>&<Product>&<Amount>&<Price
    int total = 0;
    total = total_productes;
    while (index < total_productes) {
        asprintf(&buffer, "%d&%d&%s&%d&%d", index+1, total,productes[index].name, productes[index].amount, productes[index].price);
        COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE, buffer);
        free(buffer);
        index++;
    }
    // per el mapa
    //no se si lo del index+1 i total+1 es correcte
    /*Island envia una trama per cada producte i una darrera entrada per al mapa. 
    Index comença a 1 i Total indica el nombre total de respostes.*/

    asprintf(&buffer, "%d&%d&%s&%d&%d", index+1, total+1,"Map", 1, 50);
    COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE, buffer);
    free(buffer);
}

void comprar_producte(int client_fd, char *dades, Stock *productes, int total_productes, char *odysseus_actual) {
    char *buffer;

    // dades: <Product>&<Amount>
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

    if(strcmp(producte, "MAP") == 0 && quantitat == 1) {
        // si es el mapa
        asprintf(&buffer, "OK&%s&%d&%d", producte, quantitat, 50);
        COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE, buffer);
        free(buffer);
        asprintf(&buffer, MSG_BUY_MAP, odysseus_actual);
        print(buffer);
        free(buffer);
        UTILS_freeStrings(tokens, token_count);
        return;
    }else{
        if (strcmp(producte, "MAP") == 0) {
            COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, "Only BUY MAP 1 is allowed.");
            UTILS_freeStrings(tokens, token_count);
            return;
        }
        //mirar si esta disponible i si existeix
        int trobat = 0;
        for (int i = 0; i < total_productes; i++) {
            if (strcmp(productes[i].name, producte) == 0 ) {
                trobat = 1;
                if (productes[i].amount >= quantitat) {
                    productes[i].amount -= quantitat;
                    asprintf(&buffer, "OK&%s&%d&%d", producte, quantitat, productes[i].price);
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
    }
    UTILS_freeStrings(tokens, token_count);
}

void vendre_producte(int client_fd, char *dades, Stock *productes, int total_productes, char *odysseus_actual) {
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
        for(int i=0; i < total_productes; i++) {
            if(strcmp(productes[i].name, producte) == 0) {
                productes[i].amount += quantitat;
                asprintf(&buffer, "OK&%s&%d&%d", producte, quantitat, productes[i].price * quantitat);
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
 * @Purpose: Atén les peticions dels Odysseus.
 * @Parameters: arg = punter a les dades del client.
 * @Return: No retorna cap valor.
 */
void *atendre_odysseus(void *arg) {
    OdysseusData *odyseus_data = (OdysseusData *)arg;
    int client_fd = odyseus_data->client_fd;
    Stock *productes = odyseus_data->productes;
    COMM_Message msg_rebut;
    int sortir = 0;
    char *buffer;
    char *odysseus_actual = odyseus_data->name;
    // quan ja esta permes atracar

     while (!sortir) {
        
        int bytes = COMM_recieveMsg(client_fd, &msg_rebut);
        if (bytes <= 0) {
            if (bytes == -1) {
                print("[debug] Communication error.\n");
            }
            break;
        }

        pthread_mutex_lock(&mutex_fifo);
        int estat_odyseus = odyseus_data->estat_odyseus;
        pthread_mutex_unlock(&mutex_fifo);

        switch (msg_rebut.type) {
            case COMM_DOCK: //arribada a la illa
                strcpy(odyseus_data->name, msg_rebut.data);
                odysseus_actual = odyseus_data->name;
                odyseus_data->name = odysseus_actual;
                
                asprintf(&buffer, MSG_APROACH, odysseus_actual, odyseus_data->island->nom);
                print(buffer);
                free(buffer);

                pthread_mutex_lock(&mutex_fifo);
                if (odyseus_data->estat_odyseus != DISCONNECTED) {
                    pthread_mutex_unlock(&mutex_fifo);
                    COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE_ERR, "Already docked or waiting.");
                    break;
                }
               
                if (*odyseus_data->actual_odysseus >= odyseus_data->max_odysseus) {
                     // no hauria de passar mai pero es comprova per seguretat, ja la hem dimencionat perque no hi hagi overflow
                    if (FIFO_add(odyseus_data->fifo, odysseus_actual, odyseus_data) < 0) {
                        pthread_mutex_unlock(&mutex_fifo);
                        COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE_ERR, "Queue full.");
                        break;
                    }
                    odyseus_data->estat_odyseus = WAITING;
                    asprintf(&buffer, MSG_IS_FULL, odysseus_actual);
                    print(buffer);
                    free(buffer);
                    COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE_ERR, "Port full. Waiting in queue.");
                    ///TODO: mirar si el print esta be
                } else {
                    (*odyseus_data->actual_odysseus)++;
                    odyseus_data->estat_odyseus = CONNECTED;
                    COMM_sendMessage(client_fd, COMM_DOCK, COMM_RESPONSE, "OK");
                    asprintf(&buffer, MSG_ENTER, odysseus_actual);
                    print(buffer);
                    free(buffer);
                }
                pthread_mutex_unlock(&mutex_fifo);
                
                break;

            case COMM_LIST_MARKET:
                if(estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_market);
                    llistar_market(client_fd, productes, odyseus_data->total_productes);
                    pthread_mutex_unlock(&mutex_market);
                }else{
                    print("[DEBUG] Odysseus is not connected. Cannot list market.\n");
                    COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            case COMM_BUY:

                if(estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_market);
                    comprar_producte(client_fd, (char *)msg_rebut.data, productes, odyseus_data->total_productes, odysseus_actual);
                    pthread_mutex_unlock(&mutex_market);
                }else{
                    print("[DEBUG] Odysseus is not connected. Cannot buy product.\n");
                    COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            case COMM_SELL:
                if(estat_odyseus == CONNECTED) {
                    pthread_mutex_lock(&mutex_market);
                    vendre_producte(client_fd, (char *)msg_rebut.data, productes, odyseus_data->total_productes, odysseus_actual);
                    pthread_mutex_unlock(&mutex_market);
                }else{
                    print("[DEBUG] Odysseus is not connected. Cannot sell product.\n");
                    COMM_sendMessage(client_fd, COMM_SELL, COMM_RESPONSE_ERR, "Not connected to the island.");
                }

                break;
            case COMM_DISCONNECT:
                // Handle disconnect request
                sortir = 1;

                break;
            default:
                COMM_sendMessage(client_fd, msg_rebut.type, COMM_RESPONSE_ERR, "Unknown message type.");
                asprintf(&buffer, "[DEBUG] Received unknown message type: %d\n", msg_rebut.type);
                print(buffer);
                free(buffer);
                break;
        }

     }

    //  es desconecti un canviar per el seguent
    ///TODO: per cada una de les connexions que esta esperant mirar lo del temps

    ///TODO: mirar si s'ha de fer ka desdconexio aqui i mirar si s'ha de fer tambe a ithaca
    pthread_mutex_lock(&mutex_fifo);
    if (odyseus_data->estat_odyseus == CONNECTED &&
        *odyseus_data->actual_odysseus > 0) {
        (*odyseus_data->actual_odysseus)--;
    }
    odyseus_data->estat_odyseus = DISCONNECTED;
    pthread_mutex_unlock(&mutex_fifo);
    close(client_fd);
    free(odyseus_data->name);
    free(odyseus_data);
    return NULL;
}

void alliberar_island(Island *island, Stock *productes) {
    for (int i = 0; i < island->total_routes; i++) {
        free(island->rutes[i].nom);
        free(island->rutes[i].ip);
    }
    free(island->rutes);
    free(island->nom);
    free(island->ruta);
    free(island->ip);
    free(productes);
}

/**
 * @Purpose: Inicia el procés de l'illa, carrega les dades i espera senyals.
 * @Parameters: argc = nombre d'arguments; argv = arguments de la línia
 *              d'ordres.
 * @Return: 0 si acaba correctament o 1 si els arguments no són vàlids.
 */
int main(int argc, char ** argv){
    char *buffer;
    int max_odysseus = 0;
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
    char *stock_filename = argv[2];

    // Ctrl+C
    signal(SIGINT, handleCtrlC);

    Stock *productes = NULL;
    int fd_stock;
 
    int total_productes = 0;
    
    if (llegir_fitxer_stock(stock_filename, &productes, &total_productes, &fd_stock) == 0) {
        asprintf(&buffer, "Cannot open or read stock file '%s'.\n", stock_filename);
        print(buffer);
        free(buffer);
        return 1;
    }
    
    //load config island
    
    Island island;

    if (load_island_config(island_filename, &island) == 0) {
        print("Cannot open island configuration file.\n");
        free(productes);
        return 1;
    }
    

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

    max_odysseus = island.capacitat_port;
    
    int max_connexions = island.capacitat_port + 10; 

    Fifo *fifo = FIFO_create(max_connexions);

   // passar el ip i port de la config 
    listenFD = COM_openListenConn(island.ip, island.port, max_connexions);
    if (listenFD < 0) {
        FIFO_destroy(fifo);
        alliberar_island(&island, productes);
        return 1;

    }
    int actual_odysseus = 0;
    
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
            odyseus_data->fd_stock = fd_stock;
            odyseus_data->total_productes = total_productes;
            odyseus_data->productes = productes;
            odyseus_data->estat_odyseus = DISCONNECTED;
            odyseus_data->island = &island;
            odyseus_data->actual_odysseus = &actual_odysseus;
            odyseus_data->max_odysseus = max_odysseus;
            odyseus_data->fifo = fifo;

            if (pthread_create(&client_thread, NULL, atendre_odysseus, odyseus_data) != 0) {
                close(clientFD);
                free(odyseus_data);
                print("Error creating client thread.\n");
            } 
        }
        
    }
    close(listenFD);
    close(fd_stock);
    FIFO_destroy(fifo);
    pthread_mutex_destroy(&mutex_fifo);
    pthread_mutex_destroy(&mutex_market);
    alliberar_island(&island, productes);

    return 0;
}
