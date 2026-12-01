#ifndef _MARKET_H_
#define _MARKET_H_

typedef struct {
    char *name;
    int price;
} MRKT_Product;

typedef struct {
    MRKT_Product *products;
    int count;
} MRKT_Market;


MRKT_Market MRKT_newMarket();

/**
 * Comprova si un MRKT_Market és buit.
 * @param market punter a struct MRKT_Market
 * @return `1` si és buit, `0` si conté productes.
 */
int MRKT_isEmpty(MRKT_Market *market);

int MRKT_addProduct(MRKT_Market *market, char *name, int price);

/**
 * @return El nom ben escrit d'un producte (cerca CASE INSENSITIVE). `NULL` si no existeix.
 */
char *MRKT_getRealName(MRKT_Market *market, char *product);

/**
 * Consulta el preu d'un producte a partir del seu nom
 * @param market punter a MRKT_Market del q es vol buscar
 * @param product_name nom del producte a consultar
 * @return preu del producte, -1 si no existeix cap producte amb el nom especificat.
 */
int MRKT_getProductPrice(MRKT_Market *market, char *product_name);

void MRKT_resetMarket(MRKT_Market *market);

#endif