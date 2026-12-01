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
    char *name;
    int amount; // en Kg
} STOCK_Product;

typedef struct {
    int gold;
    STOCK_Product *products;
    int product_count;
} STOCK_OdysseusStock;

int STOCK_loadStockFromConfig(char *config_path, STOCK_OdysseusStock *status);
int STOCK_loadPersistentStock(char *dir_path, STOCK_OdysseusStock *status);

/**
 * Fa la operació de comprar un producte sobre un struct STOCK_OdysseusStock
 * @param stock punter a l'struct OdysseusStock
 * @param name nom del producte
 * @param amount kg del producte a comprar
 * @param price preu per kg del producte
 */
int STOCK_buyProduct(STOCK_OdysseusStock *stock, char *name, int amount, int price);

/**
 * Fa la operació de vendre un producte sobre un struct STOCK_OdysseusStock
 * @param stock punter al struct
 * @param name nom del producte
 * @param amount kg del producte a vendre
 * @param price preu per kg del producte
 * @return STOCK_OK si tot OK, STOCK_NO_AMOUNT si no hi té prous kg per vendre, STOCK_NO_PRODUCT si no té el producte a vendre
 */
int STOCK_sellProduct(STOCK_OdysseusStock *stock, char *name, int amount, int price);

int STOCK_getGold(STOCK_OdysseusStock *stock);
void STOCK_spendGold(STOCK_OdysseusStock *stock, int amount);
void STOCK_addGold(STOCK_OdysseusStock *stock, int amount);

/**
 * Calcula els Kg restants de provisions d'Odysseus
 * @param stock TODO
 * @return Kg restants de provisions
 */
int STOCK_getTotalProvisions(STOCK_OdysseusStock *stock);

/**
 * Consumeix STOCK_RATION_KGS kg de provisions de manera equilibrada
 * @param stock punter a struct STOCK_OdysseusStock
 * @return STOCK_OK si encara queden provisions després del consum. STOCK_NO_PROVISIONS si s'han exhaurit amb aquesta operació.
 */
int STOCK_consumeRation(STOCK_OdysseusStock *stock);

int STOCK_saveStock(char *dir_path, STOCK_OdysseusStock *stock);

/**
 * Allibera la memòria dinàmica reservada per l'struct de Stock
 * @param stock punter a l'struct a alliberar
 */
void STOCK_freeStock(STOCK_OdysseusStock *stock);

/**
 * Reseteja l'stock persistent d'Odysseus de manera que la pròxima vegada que arrenci faci servir la configuració.
 * @param odysseus_dir ruta del directori on guarda fitxers l'odysseus a resetejar
 */
void STOCK_resetStock(char *odysseus_dir);

void STOCK_showProvisions(STOCK_OdysseusStock *stock);

#endif