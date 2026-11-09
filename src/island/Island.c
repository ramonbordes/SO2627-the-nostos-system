/**
 * procés Island
 */

#define _GNU_SOURCE
#include <sys/types.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

//llibreries
#include "../common/utils.h"
#include  "../lib/sphragis.h"
#include "../common/communication.h"
#include "../common/fifo.h"

////// senyals
#include <stdarg.h>
#include <signal.h>
#include <time.h>
////// threads
#include <pthread.h>

#include <errno.h>



#define MSG_APROACH ">>> %s approaching %s.\n"
#define MSG_ENTER ">>> %s has entered the port.\n"
#define MSG_IS_FULL "Port full. %s waiting offshore in the FIFO queue.\n"
#define MSG_DOCK ">>>> DOCKED sent to %s; he may enter the port.\n"
#define MSG_LEAVE ">>> %s has left.\n"
#define MSG_BUY_FOOD ">>> %s bought %d kg of %d.\n"
#define MSG_BUY_MAP ">>> %s bought the local map.\n"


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
    Stock *productes;
    int esstat_odyseus; // CONNECTED o DISCONNECTED
}OdysseusData;

// variables globals
int alliberar = 0;

int atendre_cua = 0;

mutex_t mutex_market = PTHREAD_MUTEX_INITIALIZER;

/**
 * @Purpose: Llegeix els productes del fitxer d'estoc.
 * @Parameters: filename = nom del fitxer; productes = array de productes;
 *              total_productes = nombre de productes llegits.
 * @Return: 1 si el fitxer s'ha llegit correctament o 0 si no es pot obrir
 *          o hi ha un error de lectura.
 */
int llegir_fitxer_stock(char *filename, Stock **productes, int *total_productes) {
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
}
void disminusio_provisions(){
    /*
    Els mars de Posidó no perdonen els vaixells mal preparats. Mentre un Odysseus està navegant 
    entre illes no consumirà provisions, però sí que en consumirà mentre espera davant d’un port sense poder atracar.
    Per cada 5 segons complets d’espera, la tripulació consumirà 7 kg dels aliments transportats.
    El total de provisions correspondrà en tot moment a la suma dels quilograms de menjar que 
    encara quedin a la càrrega. La política concreta utilitzada per consumir els aliments és lliure, 
    sempre que la càrrega i el total de provisions es mantinguin coherents.*/
}

void llistar_market(int client_fd, Stock *productes) {
    char *buffer;
    int index = 0;
    //Amb FLAGS 0x80: <Index>&<Total>&<Product>&<Amount>&<Price
    int total = 0;
    for (int i = 0; productes[i].amount != 0; i++) {
        total++;
    }
    while (productes[index].amount != 0) {
        asprintf(&buffer, "%d&%d&%s&%d&%d", index+1, total,productes[index].name, productes[index].amount, productes[index].price);
        COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE, buffer);
        free(buffer);
        index++;
    }
    // per el mapa
    //no se si lo del index+1 i total+1 es correcte
    /*Island envia una trama per cada producte i una darrera entrada per al mapa. 
    Index comença a 1 i Total indica el nombre total de respostes.*/

    asprintf(&buffer, "%d&%d&%s&%d&%d", index+1, total+1,"mapa", 1, 50);
    COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE, buffer);
    free(buffer);
}

void comprar_producte(int client_fd, char *dades, Stock *productes) {
    char *buffer;

    // dades: <Product>&<Amount>
    char *producte = UTILS_splitString(dades, NULL, '&');
    int quantitat = atoi(UTILS_splitString(dades,NULL, ' '));

    //mirar si esta disponible i si existeix

    int trobat = 0;
    for (int i = 0; productes[i].amount != 0; i++) {
        if (strcmp(productes[i].name, producte) == 0) {
            trobat = 1;
            if (productes[i].amount >= quantitat) {
                productes[i].amount -= quantitat;
                asprintf(&buffer, "OK&%s&%d&%d", producte, quantitat, productes[i].price);
                COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE, buffer);
                free(buffer);
                print(MSG_BUY_FOOD, producte, quantitat, productes[i].price);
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

void vendre_producte(int client_fd, char *dades, Stock *productes) {
    char *buffer;
    //DATA: <Product>&<Amount>.


    // si esta be 
    /*
    Island informa si la venda s’ha completat i retorna els ingressos obtinguts.
    ▪
    TYPE: 0x13
    ▪
    FLAGS: 0x80 si la venda es completa; 0xC0 en cas d’error.
    ▪
    DATA_LENGTH: Nombre de bytes vàlids de DATA.
    ▪
    DATA:
    o
    Amb FLAGS 0x80: OK&<Product>&<Amount>&<Income>.
    o
    Amb FLAGS 0xC0: <Reason>.*/

}

/**
 * @Purpose: Atén les peticions dels Odysseus.
 * @Parameters: arg = punter a les dades del client.
 * @Return: No retorna cap valor.
 */
void *atendre_odysseus(void *arg){
    OdysseusData *odyseus_data = (OdysseusData *)arg;
    int client_fd = odyseus_data->client_fd;
    Stock *productes = odyseus_data->productes;

    // quan ja esta permes atracar

     while (!sortir) {
        
        int bytes = COMM_recieveMsg(client_fd, &msg_rebut);
        if (bytes <= 0) {
            if (bytes == -1) {
                print("[debug] Communication error.\n");
            }
            break;
        }

        switch (msg_rebut.type) {
            case COMM_DOCK:
           
                break;
            case COM_LIST_MARKET:
                if(estat_odyseus == CONNECTED) {
                    prethread_mutex_lock(&mutex_market);
                    llistar_market(client_fd, productes);
                    prethread_mutex_unlock(&mutex_market);
                }else{
                    print("[DEBUG] Odysseus is not connected. Cannot list market.\n");
                    COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            case COMM_BUY:
           
                if(estat_odyseus == CONNECTED) {
                    prethread_mutex_lock(&mutex_market);
                    comprar_producte(client_fd, (char *)msg_rebut.data, productes);
                    prethread_mutex_unlock(&mutex_market);
                }else{
                    print("[DEBUG] Odysseus is not connected. Cannot buy product.\n");
                    COMM_sendMessage(client_fd, COMM_BUY, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                break;
            case COMM_SELL:
                if(estat_odyseus == CONNECTED) {
                    prethread_mutex_lock(&mutex_market);
                    vendre_producte(client_fd, (char *)msg_rebut.data, productes);
                    prethread_mutex_unlock(&mutex_market);
                }else{
                    print("[DEBUG] Odysseus is not connected. Cannot sell product.\n");
                    COMM_sendMessage(client_fd, COMM_SELL, COMM_RESPONSE_ERR, "Not connected to the island.");
                }
                
                break;
            case COMM_DISCONNECT:
                // Handle disconnect request
                break;
            default:
                COMM_sendMessage(client_fd, COMM_LIST_MARKET, COMM_RESPONSE_ERR, "Unknown message type.");
                asprintf(&buffer, "[DEBUG] Received unknown message type: %d\n", msg_rebut.type);
                print(buffer);
                free(buffer);
                break;
        }

     }

    //  es desconecti un canviar per el seguent
    ///TODO: per cada una de les connexions que esta esperant mirar lo del temps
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
 
    int total_productes = 0;
    
    if (llegir_fitxer_stock(stock_filename, &productes, &total_productes) == 0) {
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
    if (listenFD == ERR_CODE_SOCKET) {
        return 1;
    }
    int actual_odysseus = 0;
    
    // començar a escoltar connexions entrants
    while (!alliberar) {
        FD_ZERO(&current_sockets);
        FD_SET(listenFD, &current_sockets);
        // Make a copy because select is destructive
        

        // Wait for activity on any socket
        int activity = select(FD_SETSIZE, &current_sockets, NULL, NULL, NULL);

        if (activity < 0 && errno != EINTR) {
            print(ERR_SLCT);
            continue;
        }

        // Loop through all FDs
       
        if (FD_ISSET(i, &current_sockets)) {

            // Handle new client connection
            if (i == listenFD) {

                // Accept the client
                int clientFD = accept(listenFD, NULL, NULL);
                if(actual_odysseus >= max_odysseus){
                    print("[DEBUG] Maximum number of Odysseus reached. Queuing connection.\n");
                    FIFO_push(fifo, clientFD);
                    atendre_cua = 1;
                }else{
                    if(FIFO_isEmpty(fifo) == 0){
                        atendre_cua = 0;
                    }
                    actual_odysseus++;
                    pthread_t client_thread;

                    OdysseusData *odyseus_data = malloc(sizeof(OdysseusData));
                    odyseus_data->client_fd = clientFD;
                    odyseus_data->productes = productes;
                    odyseus_data->esstat_odyseus = CONNECTED;

                    if (pthread_create(&client_thread, NULL, atendre_odysseus,odyseus_data) != 0) {
                        close(clientFD);
                        free(odyseus_data);
                        print("Error creating client thread.\n");
                    }
                  

                }
            }  
        }
        
    }
    close(listenFD);
    while (!FIFO_isEmpty(dades.cua)) close(FIFO_pop(dades.cua));   // els que esperaven
    FIFO_destroy(dades.cua);
    pthread_mutex_destroy(&dades.mutex);
    for(int i = 0; i < island.total_routes; i++){
        free(island.rutes[i].nom);
        free(island.rutes[i].ip);
    }
    free(productes);
    free(island.nom);
    free(island.ruta);
    free(island.ip);
    free(island.rutes);

    return 0;
}
