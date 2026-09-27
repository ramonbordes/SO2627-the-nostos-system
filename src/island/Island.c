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

#define print(x)        write(STDOUT_FILENO, x, strlen(x))
#define print_fd(fd, x) write(fd, x, strlen(x))

/**/
typedef struct {
    char nom[100];  // nom del producte
    int quantitat;  // en quilograms
    int preu;  // expressat en gold per quilogram   
} Stock;

typedef struct {
    char *nom;
    char *id;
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





int main(int argc, char ** argv){
    if (argc != 3) {
        print("./S0 <stock file> <island file>\n");
        return(1);
    }
    // Si argc == 3 --> guarda els noms dels fitxers
    char *stock_filename = argv[1];
    char *island_filename = argv[2];
    

   // llegeix fitxer de stock
    int fd_stock = open (stock_filename, O_RDONLY);
    if (fd_stock == -1) { // per si es fa un error a la lectura
        print("Cannot open stock file!\n");
        return(1);
    }

    Stock *productes = NULL;
    int total_productes = 0;
    int mida = 0;
    
    while(1){
        Stock aux;
        
        mida = (int)read(fd_stock, &aux, sizeof(Stock));
        if(mida == 0) break;
        if (mida < 0){
            print("Error reading stock!\n");
            free(productes);
            close(fd_stock);
            return 1;
        }
        if (mida < (int)sizeof(Stock)){
            print("Error reading stock!\n");
            break;
        }
        productes = realloc(productes, (total_productes + 1) * sizeof(Stock));
        productes[total_productes] = aux;
        total_productes++;
    }
    close(fd_stock);

    //////////////// fitxer island
    int fd_island = open(island_filename, O_RDONLY);
    if (fd_island < 0) {
        print("Cannot open island file!");
        free(productes);
        return 1;
    }

    Island island;
   
    //lectura de fitxer island
    //omplir l'esturucura de island

    char *temp;
    temp = read_until(fd_island, '\n');
    island.nom = temp;

    island.ruta = read_until(fd_island, '\n');

    temp = read_until(fd_island, ' ');
    island.ip = temp;

    temp = read_until(fd_island, '\n');
    if(temp == NULL){
        print("Error reading island file_port!\n");
    }else {
        island.port = atoi(temp);
        free(temp);
    }

    temp = read_until(fd_island, '\n');
    if(temp == NULL){
        print("Error reading island file_cap!\n");
    }else {
        island.capacitat_port = atoi(temp);
        free(temp);
    }
    

    temp = read_until(fd_island, '\n');
    //llegir ----ROUTES----
    free(temp);
    island.total_routes = 0;
    island.rutes = NULL;

    while (1) {
        temp = read_until(fd_island, ' ');
        if (temp == NULL) break;          

        island.rutes = realloc(island.rutes, (island.total_routes + 1) * sizeof(Route));
        island.rutes[island.total_routes].nom = temp;

        island.rutes[island.total_routes].id = read_until(fd_island, ' ');

        temp = read_until(fd_island, '\n');
        if(temp == NULL){
            print("Error reading island file!\n");
        }else{
            island.rutes[island.total_routes].port = atoi(temp);
        }
        free(temp);
        island.total_routes++;
    }

    //////////////// frees
    for(int i = 0; i < island.total_routes; i++){
        free(island.rutes[i].nom);
        free(island.rutes[i].id);
    }

    free(productes);
    free(island.nom);
    free(island.ruta);
    free(island.ip);
    free(island.rutes);
    close(fd_island);

    return 0;
}
