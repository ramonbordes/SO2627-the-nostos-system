/***
 * Island.c - 
 lecutra de stok 
 */

#define _GNU_SOURCE
#include <sys/types.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "../common/utils.h"
#include  "../lib/sphragis.h"

// signals
#include <stdarg.h>
#include <signal.h>
#define print(x)        write(STDOUT_FILENO, x, strlen(x))
#define print_fd(fd, x) write(fd, x, strlen(x))


typedef struct {
    char name[100];  // nom del producte
    int amount;  // en quilograms
    int price;  // expressat en gold per quilogram   
} Stock;

typedef struct {
    char *nom;
    char *ip;
    int port;
} Route;

typedef struct {
    char *nom;  //nom de la illa
    char *ruta; 
    char *ip;
    int port;
    int capacitat_port;
    int total_routes;
    Route *rutes; // array de ids de les illes a les quals es pot navegar directament
} Island;

int alliberar = 0;

void llegir_fitxer_stock(char *filename, Stock **productes, int *total_productes) {
    int fd_stock = open(filename, O_RDONLY);
    if (fd_stock == -1) {
        print("Cannot open stock file!\n");
        return;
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
            return;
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
}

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

void load_island_config(char *island_filename, Island *island) {
    
    int fd_island = open(island_filename, O_RDONLY);
    if (fd_island < 0) {
        print("Cannot open island file!");
        return;
    }

    char *temp;
    temp = read_until(fd_island, '\r');
    island->nom = temp;

    island->ruta = read_until(fd_island, '\n');

    temp = read_until(fd_island, ' ');
    island->ip = temp;

    temp = read_until(fd_island, '\n');
    if(temp == NULL){
        print("Error reading island file_port!\n");
    }else {
        island->port = atoi(temp);
        free(temp);
    }

    temp = read_until(fd_island, '\n');
    if(temp == NULL){
        print("Error reading island file_cap!\n");
    }else {
        island->capacitat_port = atoi(temp);
        free(temp);
    }

    temp = read_until(fd_island, '\n');
    //llegir ----ROUTES----
    free(temp);
    island->total_routes = 0;
    island->rutes = NULL;
    SPHRAGIS_Island island_comprovacio;

    island_comprovacio.name = island->nom;
    island_comprovacio.known_islands = NULL;
    island_comprovacio.known_island_count = 0;

    while (1) {
        temp = read_until(fd_island, ' ');
        if (temp == NULL) break;          

        Route *noves_rutes = realloc(island->rutes, (island->total_routes + 1) * sizeof(Route));
        if (noves_rutes == NULL) {
            print("Error allocating island routes!\n");
            free(temp);
            break;
        }
        island->rutes = noves_rutes;
        island->rutes[island->total_routes].nom = temp;

        island->rutes[island->total_routes].ip = read_until(fd_island, ' ');

        temp = read_until(fd_island, '\n');
        if(temp == NULL){
            print("Error reading island file!\n");
        }else{
            island->rutes[island->total_routes].port = atoi(temp);
        }
        free(temp);
       

        char **noves_known_islands = realloc(
            island_comprovacio.known_islands,
            (island_comprovacio.known_island_count + 1) *
                sizeof(*island_comprovacio.known_islands)
        );
        if (noves_known_islands == NULL) {
            print("Error allocating known islands!\n");
            free(island->rutes[island->total_routes].nom);
            free(island->rutes[island->total_routes].ip);
            break;
        }

        island_comprovacio.known_islands = noves_known_islands;
        island_comprovacio.known_islands[
            island_comprovacio.known_island_count
        ] = strdup(island->rutes[island->total_routes].nom);
        if (island_comprovacio.known_islands[
                island_comprovacio.known_island_count
            ] == NULL) {
            print("Error duplicating known island name!\n");
            break;
        }
        island_comprovacio.known_island_count++;

         
        island->total_routes++;
    }
    
    if(SPHRAGIS_filter_island_configuration(&island_comprovacio) != island->total_routes){
       edit_island_config(island, &island_comprovacio);   
    }

    for (int i = 0; i < island_comprovacio.known_island_count; i++) {
        free(island_comprovacio.known_islands[i]);
    }
    free(island_comprovacio.known_islands);

    close(fd_island);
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



int main(int argc, char ** argv){
    
    if (argc != 3) {
        print("./S0 <stock file> <island file>\n");
        return(1);
    }
    // Si argc == 3 --> guarda els noms dels fitxers
    char *island_filename = argv[1];
    char *stock_filename = argv[2];
   

    for(int i = 1; i < NSIG; i++) {
        if (i != SIGKILL && i != SIGSTOP) signal(i, ksighandler); 
    }

    Stock *productes = NULL;
 
    int total_productes = 0;
    
    llegir_fitxer_stock(stock_filename, &productes, &total_productes);
    
    //load config island
    
    Island island;

    load_island_config(island_filename, &island);   
    

    char *buffer;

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
