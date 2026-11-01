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


#define ERR_CODE_SOCKET -1
#define ERR_ARGS "ERROR: The number of arguments is not 2."
#define ERR_SOCKET "ERROR: Could not create socket\n"
#define ERR_CONV_IP "ERROR: Could not convert IP address\n"
#define ERR_BIND "ERROR: Could not bind to port\n"
#define ERR_ACCEPT "ERROR accepting connection\n"
#define ERR_SLCT "Error waiting for connections\n"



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

// variables globals
int alliberar = 0;
fd_set current_sockets;
fd_set ready_sockets;
int listenFD;
int *conn = NULL;
int totalConnected = 0;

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

/**
 * @Purpose: Atén les peticions d'Odysseus.
 * @Parameters: fd_client = descriptor del client.
 * @Return: No retorna cap valor.
 */

/*void *atendre_odysseus(void *arg) {
    ///TODO: Implement the logic for handling Odysseus requests

    return NULL;
}*/
/**
 * @Purpose: Inicia el procés de l'illa, carrega les dades i espera senyals.
 * @Parameters: argc = nombre d'arguments; argv = arguments de la línia
 *              d'ordres.
 * @Return: 0 si acaba correctament o 1 si els arguments no són vàlids.
 */
int main(int argc, char ** argv){
    char *buffer;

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
    
    int max_connexions = island.capacitat_port + 10; 
    // mirar conexions
    ///TODO: fer la cua

   // passar el ip i port de la config 
    listenFD = COM_openListenConn(island.ip, island.port, max_connexions);
    if (listenFD == ERR_CODE_SOCKET) {
        return 1;
    }

    // al principi no hi ha cap connexió    
    FD_ZERO(&current_sockets);
    FD_SET(listenFD, &current_sockets);

    ///TODO: fer la cua
    
    // començar a escoltar connexions entrants
    while (!alliberar) {
        // Make a copy because select is destructive
        ready_sockets = current_sockets;

        // Wait for activity on any socket
        int activity = select(FD_SETSIZE, &ready_sockets, NULL, NULL, NULL);

        if (activity < 0 && errno != EINTR) {
            print(ERR_SLCT);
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
                    print("Odysseus connected.\n");

                }  else {
                    // Handle client message

                    //pthread_t client_thread;
                    int *client_fd = malloc(sizeof(int));

                    *client_fd = i;

                    //pthread_create(&client_thread, NULL, atendre_odysseus, client_fd);
                }
            }
        }
    }
    

    
    while (!alliberar) {
        pause();
    }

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
