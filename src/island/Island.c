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

#include "../common/utils.h"
#include  "../lib/sphragis.h"

// senyals
#include <stdarg.h>
#include <signal.h>
#define print(x)        write(STDOUT_FILENO, x, strlen(x))
#define print_fd(fd, x) write(fd, x, strlen(x))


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

int alliberar = 0;

/**
 * @Purpose: Llegeix els productes del fitxer d'estoc.
 * @Parameters: filename = nom del fitxer; productes = array de productes;
 *              total_productes = nombre de productes llegits.
 * @Return: No retorna cap valor.
 */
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
 * @Return: No retorna cap valor.
 */
void load_island_config(char *island_filename, Island *island) {
    
    int fd_island = open(island_filename, O_RDONLY);
    if (fd_island < 0) {
        print("Cannot open island file!");
        return;
    }

    char *temp;
    char *aux;

    temp = read_until(fd_island, '\n');
    island->nom = trimString(temp);
    free(temp);

    temp = read_until(fd_island, '\n');
    island->ruta = trimString(temp);
    free(temp);

    temp = read_until(fd_island, ' ');
    island->ip = trimString(temp);
    free(temp);

    temp = read_until(fd_island, '\n');
    aux = trimString(temp);
    free(temp);
    if(aux == NULL){
        print("Error reading island file_port!\n");
    } else {
        island->port = atoi(aux);
        free(aux);
    }

    temp = read_until(fd_island, '\n');
    aux = trimString(temp);
    free(temp);
    if (aux == NULL) {
        print("Error reading island file_cap!\n");
    } else {
        island->capacitat_port = atoi(aux);
        free(aux);
    }

    temp = read_until(fd_island, '\n'); //llegir ----ROUTES----
    free(temp);
    
    island->total_routes = 0;
    island->rutes = NULL;
    SPHRAGIS_Island island_comprovacio;

    island_comprovacio.name = strdup(island->nom);
    island_comprovacio.known_islands = NULL;
    island_comprovacio.known_island_count = 0;

    while (1) {
        Route r;
        temp = read_until(fd_island, '\n');
        if (temp == NULL) break;

        char *line = trimString(temp);
        free(temp);
        int token_count;
        char **tokens = splitString(line, &token_count, ' ');
        free(line);

        if (token_count != 3) {
            print("Error reading route. Skipping this route.\n");
            for (int i = 0; i < token_count; i++) free(tokens[i]);
            free(tokens);
            break;
        }

        r.nom = strdup(tokens[0]);
        r.ip = strdup(tokens[1]);
        if (isInteger(tokens[2])) r.port = atoi(tokens[2]);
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

        /*temp = read_until(fd_island, ' ');
        if (temp == NULL) break;    

        island->rutes = realloc(island->rutes, (island->total_routes + 1) * sizeof(Route));
        if (island->rutes == NULL) {
            print("Error allocating island routes!\n");
            free(temp);
            break;
        }
        island->rutes[island->total_routes].nom = trimString(temp);
        free(temp);

        temp = read_until(fd_island, ' ');
        island->rutes[island->total_routes].ip = trimString(temp);
        free(temp);

        temp = read_until(fd_island, '\n');
        if (temp == NULL) print("cacaaaa\n");
        aux = trimString(temp);
        free(temp);
        if(aux == NULL){
            print("Error reading island file!\n");
        }else{
            island->rutes[island->total_routes].port = atoi(aux);
            free(aux);
        }

        island_comprovacio.known_islands = realloc(
            island_comprovacio.known_islands, 
            (island_comprovacio.known_island_count + 1) * sizeof(char *)
        );

        if (island_comprovacio.known_islands == NULL) {
            print("Error allocating known islands!\n");
            free(island->rutes[island->total_routes].nom);
            free(island->rutes[island->total_routes].ip);
            break;
        }

        island_comprovacio.known_islands[island_comprovacio.known_island_count] = strdup(island->rutes[island->total_routes].nom);
        island_comprovacio.known_island_count++;

         
        island->total_routes++;*/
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
    
    llegir_fitxer_stock(stock_filename, &productes, &total_productes);
    
    //load config island
    
    Island island;

    load_island_config(island_filename, &island);   
    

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
