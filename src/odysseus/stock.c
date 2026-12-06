/***********************************************
*
* @Purpose: Modul Stock gestiona les dades persistents del stock d'un procés Odysseus
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 04/12/2026
* @Last modification date: 06/12/2026
*
************************************************/
#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include "../common/utils.h"
#include "stock.h"

/**
 * Carrega un stock des d'un file descriptor.
 * @param fd file descriptor del fitxer
 * @param stock punter a l'stock a carregar
 * @return 1 si tot va bé, 0 si hi ha hagut un error
 */
int STOCK_loadFromFD(int fd, STOCK_Stock *stock) {

    // Llegeix gold
    char *buf = UTILS_readUntil(fd, '\n');
    if (buf == NULL) return 0;
    char *aux = UTILS_trimString(buf);
    free(buf);

    stock->gold = atoi(aux);
    free(aux);

    // Llegeix # productes
    buf = UTILS_readUntil(fd, '\n');
    if (buf == NULL) return 0;
    aux = UTILS_trimString(buf);
    free(buf);

    stock->product_count = atoi(aux);
    free(aux);
    stock->products = (STOCK_Product *)malloc(sizeof(STOCK_Product) * stock->product_count);

    // Llegeix cada producte
    for (int i = 0; i < stock->product_count; i++) {
        stock->products[i].name = UTILS_readUntil(fd, ' ');
        print(stock->products[i].name);//debug
        print(" ");//debug
        if (stock->products[i].name == NULL) {
            for (int j = 0; j < i; j++) free(stock->products[j].name);
            free(stock->products);
            return 0;
        }

        buf = UTILS_readUntil(fd, '\n');
        print(buf);//debug
        print("\n");
        if (buf == NULL) {
            free(stock->products[i].name);
            for (int j = 0; j < i; j++) free(stock->products[j].name);
            free(stock->products);
            return 0;
        }
        aux = UTILS_trimString(buf);
        free(buf);

        stock->products[i].amount = atoi(aux);
        free(aux);
    }

    return 1;
}
/**
 * Carrega un stock des d'un fitxer de configuració.
 * @param config_path path al fitxer de configuració
 * @param stock punter a l'stock a carregar
 * @return 1 si tot va bé, 0 si hi ha hagut un error
 */
int STOCK_loadStockFromConfig(char *config_path, STOCK_Stock *stock) {
    int fd = open(config_path, O_RDONLY);
    if (fd == -1) return 0;

    // Salta les dades de configuració "irrellevants" (carpeta, nom, IP i Ports Ihtaca i Aeaea)
    lseek(fd, 0, SEEK_SET);
    for (int i = 0; i < 3; i++) {
        char *buf = UTILS_readUntil(fd, '\n');
        print(buf);//debug
        print("\n");
        if (buf == NULL) {
            close(fd);
            return 0;
        }
        free(buf);
    }
    
    int ret = STOCK_loadFromFD(fd, stock);
    close(fd);
    return ret;
}

/**
 * Carrega un stock persistent des d'un directori.
 * @param dir_path path al directori
 * @param stock punter a l'stock a carregar
 * @return 1 si tot va bé, 0 si hi ha hagut un error
 */
int STOCK_loadPersistentStock(char *dir_path, STOCK_Stock *stock) {
    char *path;
    asprintf(&path, "%s/%s", dir_path, STOCK_FILENAME);

    int fd = open(path, O_RDONLY);
    free(path);
    if (fd == -1) {
        return 0;
    }

    lseek(fd, 0, SEEK_SET);
    int ret = STOCK_loadFromFD(fd, stock);
    close(fd);
    return ret;
}

/**
 * Retorna el nom real d'un producte, si existeix.
 * @param stock punter a l'stock
 * @param product nom del producte a buscar
 * @return El nom ben escrit d'un producte (cerca CASE INSENSITIVE). `NULL` si no existeix.
 */
char *STOCK_getRealName(STOCK_Stock *stock , char *product) {
    for (int i = 0; i < stock->product_count; i++) {
        if (!strcasecmp(product, stock->products[i].name)) {
            return stock->products[i].name;
        }
    }
    return NULL;
}

/**
 * Comprova si es pot comprar una quantitat determinada d'un producte a un preu concret
 * @param stock punter al struct STOCK_Stock
 * @param amount quantitat [kg] a comprovar
 * @param price preu per kg a comprovar [gold/kg]
 * @return STOCK_OK si es podria comprar, sino STOCK_NO_GOLD
 */
int STOCK_canBuy(STOCK_Stock *stock, int amount, int price) {
    return (stock->gold >= (price * amount) ? STOCK_OK : STOCK_NO_GOLD);
}

/**
 * Fa la operació de comprar un producte sobre un struct STOCK_Stock
 * @param stock punter a l'struct OdysseusStock
 * @param name nom del producte
 * @param amount kg del producte a comprar
 * @param cost cost TOTAL del producte (amount[kg] * price[gold/kg])
 * @return STOCK_OK si tot OK, STOCK_NO_GOLD si no té prous diners per comprar-lo
 */
int STOCK_buyProduct(STOCK_Stock *stock, char *name, int amount, int cost) {
    if (stock->gold < cost) return STOCK_NO_GOLD;

    for (int i = 0; i < stock->product_count; i++) {
        if (!strcasecmp(name, stock->products[i].name)) {
            stock->gold -= cost;
            stock->products[i].amount += amount;
            return STOCK_OK;
        }
    }
    // Nou producte
    stock->products = (STOCK_Product *)realloc(stock->products, sizeof(STOCK_Product) * (stock->product_count + 1));
    stock->products[stock->product_count].name = strdup(name);
    stock->products[stock->product_count].amount = amount;
    stock->product_count++;
    stock->gold -= cost;
    return STOCK_OK;
}

/**
 * Comprova si es pot vendre una quantitat determinada d'un producte
 * @param stock punter a struct STOCK_Stock
 * @param product nom del producte
 * @param amount quantitat [kg] de prodcute a "vendre"
 * @return STOCK_OK si es pot fer la venda, sino STOCK_NO_AMOUNT o STOCK_NO_PRODUCT
 */
int STOCK_canSell(STOCK_Stock *stock, char *product, int amount) {
    for (int i = 0; i < stock->product_count; i++) {
        if (!strcasecmp(product, stock->products[i].name)) {
            if (stock->products[i].amount >= amount) return STOCK_OK;   // Suficient quantitat
            else return STOCK_NO_AMOUNT;
        }
    }
    // Producte no trobat
    return STOCK_NO_PRODUCT;
}

/**
 * Fa la operació de vendre un producte sobre un struct STOCK_Stock
 * @param stock punter al struct
 * @param name nom del producte
 * @param amount kg del producte a vendre
 * @param income guany total de la venda (amount[kg] * price[gold/kg])
 * @return STOCK_OK si tot OK, STOCK_NO_AMOUNT si no en té prous kg per vendre, STOCK_NO_PRODUCT si no té el producte a vendre
 */
int STOCK_sellProduct(STOCK_Stock *stock, char *name, int amount, int income) {
    for (int i = 0; i < stock->product_count; i++) {
        // Cerca CASE INSENSITIVE
        if (!strcasecmp(name, stock->products[i].name)) {
            if (stock->products[i].amount < amount) return STOCK_NO_AMOUNT;

            // Suficient amount
            stock->gold += income;
            stock->products[i].amount -= amount;
            return STOCK_OK;
        }
    }
    return STOCK_NO_PRODUCT;
}

/**
 * Obtenir el total de gold d'un stock.
 * @param stock punter a l'stock
 * @return el total de gold
 */
int STOCK_getGold(STOCK_Stock *stock) {
    return stock->gold;
}

/**
 * Resta una quantitat de gold a un stock.
 * @param stock punter a l'stock
 * @param amount quantitat de gold a restar
 */
void STOCK_spendGold(STOCK_Stock *stock, int amount) {
    stock->gold -= amount;
}

/**
 * Afegeix una quantitat de gold a un stock.
 * @param stock punter a l'stock
 * @param amount quantitat de gold a afegir
 */
void STOCK_addGold(STOCK_Stock *stock, int amount) {
    stock->gold += amount;
}

/**
 * Calcula els Kg restants de provisions d'Odysseus
 * @param stock TODO
 * @return Kg restants de provisions
 */
int STOCK_getTotalProvisions(STOCK_Stock *stock) {
    int total_kg = 0;
    for (int i = 0; i < stock->product_count; i++) total_kg += stock->products[i].amount;
    return total_kg;
}

/**
 * Consumeix 7 kg de provisions de manera equilibrada
 * @param stock punter a struct STOCK_Stock
 * @return STOCK_OK si encara queden provisions després del consum. STOCK_NO_PROVISIONS si s'han exhaurit amb aquesta operació.
 */
int STOCK_consumeRation(STOCK_Stock *stock) {
    int hits = 0;   
    int misses = 0;  // misses consecutius
    int i = 0;
    while (hits < STOCK_RATION_KGS && misses < stock->product_count) {
        if (stock->products[i].amount > 0) {
            stock->products[i].amount--;
            hits++;
            misses = 0;
        } else {
            misses++;
        }
        i++;
        if (i >= stock->product_count) i = 0;
    }
    // Comprova si s'han acabat les provisions
    return (STOCK_getTotalProvisions(stock) > 0) ?  STOCK_OK : STOCK_NO_PROVISIONS;
}

/**
 * Guarda un stock en un fitxer.
 * @param dir_path path al directori on es guarda el fitxer
 * @param stock punter a l'stock a guardar
 * @return 1 si tot va bé, 0 si hi ha hagut un error
 */
int STOCK_saveStock(char *dir_path, STOCK_Stock *stock) {
    char *path;
    asprintf(&path, "%s/%s", dir_path, STOCK_FILENAME);

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0664);
    free(path);
    if (fd == -1) return 0;

    // Escriu el gold i el # de productes
    char *buf;
    asprintf(&buf, "%d\n%d\n", stock->gold, stock->product_count);
    write(fd, buf, strlen(buf));
    free(buf);

    // Escriu llista de productes
    for (int i = 0; i < stock->product_count; i++) {
        asprintf(&buf, "%s %d\n", stock->products[i].name, stock->products[i].amount);
        write(fd, buf, strlen(buf));
        free(buf);
    }

    close(fd);
    return 1;
}

/**
 * Allibera la memòria dinàmica reservada per l'struct de Stock
 * @param stock punter a l'struct a alliberar
 */
void STOCK_freeStock(STOCK_Stock *stock) {
    for (int i = 0; i < stock->product_count; i++) free(stock->products[i].name);
    free(stock->products);
}

// L'estat "RESETEJAT" és quan NO existeix el fitxer STOCK_FILENAME a la carpeta de l'Odysseus
/**
 * Reseteja l'stock persistent d'Odysseus de manera que la pròxima vegada que arrenci faci servir la configuració.
 * @param odysseus_dir ruta del directori on guarda fitxers l'odysseus a resetejar
 */
void STOCK_resetStock(char *odysseus_dir) {
    char *path;
    asprintf(&path, "%s/%s", odysseus_dir, STOCK_FILENAME);
    unlink(path);// TODO s'ha de fer d'una altra manera ???
    free(path);
}

/**
 * Mostra les proves d'un stock.
 * @param stock punter a l'stock
 */
void STOCK_showProvisions(STOCK_Stock *stock) {
    char *buf;

    asprintf(&buf, "Gold: %d\n", stock->gold);
    print(buf);
    free(buf);

    print("\nCargo:\n");
    for (int i = 0; i < stock->product_count; i++) {
        if (stock->products[i].amount > 0) {
            asprintf(&buf, "%s: %d kg\n", stock->products[i].name, stock->products[i].amount);
            print(buf);
            free(buf);
        }
    }

    asprintf(&buf, "Total provisions: %d kg\n", STOCK_getTotalProvisions(stock));
    print(buf);
    free(buf);
}