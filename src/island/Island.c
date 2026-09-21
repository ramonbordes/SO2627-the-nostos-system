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

#include "BasicFunctions.h"
#include "Island.h"
#include  "sphragis.h"

#define print(x)        write(STDOUT_FILENO, x, strlen(x))
#define print_fd(fd, x) write(fd, x, strlen(x))

/**/
typedef struct {
    char nom[25];
    int quantitat;  // en quilograms
    int preu;  // expressat en gold per quilogram   
} Stock;


typedef struct {
    char nom[25];
    char *ruta; 
    int ip;
    char *port;
    int capacitat_port;
    int total_routes;
    int *rutes; // array de ids de les illes a les quals es pot navegar directament
} Island;


typedef struct {
    char nom[25];
    int id;
    int port;
} Session;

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

    /*
    Session *sessions = NULL;
    int total_sessions = 0;
    while(1){
        char *temp;
        temp = read_until(fd_sessions, '&');
        if (temp == NULL) break;    // Si ha arribat a EOF, para de llegir

        sessions = realloc(sessions, (total_sessions + 1) * sizeof(Session));
        // modelID
        sessions[total_sessions].modelID = atoi(temp);
        free(temp);
        // sessionID
        temp = read_until(fd_sessions, '&');
        sessions[total_sessions].sessionID = atoi(temp);
        free(temp);
        // question
        sessions[total_sessions].question = read_until(fd_sessions, '&');
        // response_score
        temp = read_until(fd_sessions, '&');
        sessions[total_sessions].response_score = atoi(temp);
        free(temp);
        // empatny_index
        temp = read_until(fd_sessions, '\n');
        sessions[total_sessions].empathy_index = atoi(temp);
        free(temp);
        
        total_sessions++;
    }
    close(fd_sessions);
    */


    //////////////// frees
    
    
    return 0;
}
