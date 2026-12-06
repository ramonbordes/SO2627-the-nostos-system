/***********************************************
*
* @Purpose: Modul Stock gestiona les dades persistents del stock d'un procés Odysseus
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 04/12/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef _STOCK_H_
#define _STOCK_H_

#define STOCK_FILENAME "stock.dat"
#define STOCK_RATION_KGS 7

#define STOCK_OK 0
#define STOCK_NO_PRODUCT 1
#define STOCK_NO_AMOUNT 2
#define STOCK_NO_GOLD 3

#define STOCK_NO_PROVISIONS 4

typedef struct {
    char *name;     // nom del producte
    int amount;     // en Kg
} STOCK_Product;

typedef struct {
    int gold;                   // en gold
    STOCK_Product *products;    // array de productes
    int product_count;         // Nombre de productes de la matriu
} STOCK_Stock;

/**
 * Carrega un stock des d'un fitxer de configuració.
 * @param config_path path al fitxer de configuració
 * @param status punter a l'struct STOCK_Stock a omplir
 * @return 1 si tot va bé, 0 si hi ha hagut un error
 */
int STOCK_loadStockFromConfig(char *config_path, STOCK_Stock *status);
/**
 * Carrega un stock persistent des d'un directori.
 * @param dir_path path al directori on es troba el fitxer de stock
 * @param status punter a l'struct STOCK_Stock a omplir
 * @return 1 si tot va bé, 0 si hi ha hagut un error
 */
int STOCK_loadPersistentStock(char *dir_path, STOCK_Stock *status);

/**
 * Obte el nom real d'un producte (cerca CASE INSENSITIVE).
 * @param stock punter a l'struct STOCK_Stock
 * @param product nom del producte a buscar
 * @return El nom ben escrit d'un producte (cerca CASE INSENSITIVE). `NULL` si no existeix.
 */
char *STOCK_getRealName(STOCK_Stock *stock , char *product);

/**
 * Comprova si es pot comprar una quantitat determinada d'un producte a un preu concret
 * @param stock punter al struct STOCK_Stock
 * @param amount quantitat [kg] a comprovar
 * @param price preu per kg a comprovar [gold/kg]
 * @return STOCK_OK si es podria comprar, sino STOCK_NO_GOLD
 */
int STOCK_canBuy(STOCK_Stock *stock, int amount, int price);
/**
 * Fa la operació de comprar un producte sobre un struct STOCK_Stock
 * @param stock punter a l'struct OdysseusStock
 * @param name nom del producte
 * @param amount kg del producte a comprar
 * @param cost cost TOTAL del producte (amount[kg] * price[gold/kg])
 * @return STOCK_OK si tot OK, STOCK_NO_GOLD si no té prous diners per comprar-lo
 */
int STOCK_buyProduct(STOCK_Stock *stock, char *name, int amount, int cost);

/**
 * Comprova si es pot vendre una quantitat determinada d'un producte
 * @param stock punter a struct STOCK_Stock
 * @param product nom del producte
 * @param amount quantitat [kg] de prodcute a "vendre"
 * @return STOCK_OK si es pot fer la venda, sino STOCK_NO_AMOUNT o STOCK_NO_PRODUCT
 */
int STOCK_canSell(STOCK_Stock *stock, char *product, int amount);
/**
 * Fa la operació de vendre un producte sobre un struct STOCK_Stock
 * @param stock punter al struct
 * @param name nom del producte
 * @param amount kg del producte a vendre
 * @param income guany total de la venda (amount[kg] * price[gold/kg])
 * @return STOCK_OK si tot OK, STOCK_NO_AMOUNT si no en té prous kg per vendre, STOCK_NO_PRODUCT si no té el producte a vendre
 */
int STOCK_sellProduct(STOCK_Stock *stock, char *name, int amount, int income);
/**
 * Obtenir el total de gold d'un stock.
 * @param stock punter a l'stock
 * @return el total de gold
 */
int STOCK_getGold(STOCK_Stock *stock);
/**
 * Resta una quantitat de gold a un stock.
 * @param stock punter a l'stock
 * @param amount quantitat de gold a restar
 */
void STOCK_spendGold(STOCK_Stock *stock, int amount);
/**
 * Afegeix una quantitat de gold a un stock.
 * @param stock punter a l'stock
 * @param amount quantitat de gold a afegir
 */
void STOCK_addGold(STOCK_Stock *stock, int amount);

/**
 * Calcula els Kg restants de provisions d'Odysseus
 * @param stock TODO
 * @return Kg restants de provisions
 */
int STOCK_getTotalProvisions(STOCK_Stock *stock);

/**
 * Consumeix STOCK_RATION_KGS kg de provisions de manera equilibrada
 * @param stock punter a struct STOCK_Stock
 * @return STOCK_OK si encara queden provisions després del consum. STOCK_NO_PROVISIONS si s'han exhaurit amb aquesta operació.
 */
int STOCK_consumeRation(STOCK_Stock *stock);

/**
 * Guarda un stock en un fitxer.
 * @param dir_path path al directori on es guarda el fitxer
 * @param stock punter a l'stock a guardar
 * @return 1 si tot va bé, 0 si hi ha hagut un error
 */
int STOCK_saveStock(char *dir_path, STOCK_Stock *stock);

/**
 * Allibera la memòria dinàmica reservada per l'struct de Stock
 * @param stock punter a l'struct a alliberar
 */
void STOCK_freeStock(STOCK_Stock *stock);

/**
 * Reseteja l'stock persistent d'Odysseus de manera que la pròxima vegada que arrenci faci servir la configuració.
 * @param odysseus_dir ruta del directori on guarda fitxers l'odysseus a resetejar
 */
void STOCK_resetStock(char *odysseus_dir);

/**
 * Mostra les proves d'un stock.
 * @param stock punter a l'stock
    */
void STOCK_showProvisions(STOCK_Stock *stock);

#endif