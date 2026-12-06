/***********************************************
*
* @Purpose: Modul Market gestiona les dades del mercat d'una illa visitada per odysseus per facilitar saber els preus
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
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
#include <strings.h>

#include "market.h"

/**
 * Crea un nou mercat.
 * @return Estructura MRKT_Market inicialitzada.
 */
MRKT_Market MRKT_newMarket() {
    MRKT_Market market;
    market.count = 0;
    market.products = NULL;
    return market;
}

/**
 * Comprova si un MRKT_Market és buit.
 * @param market punter a struct MRKT_Market
 * @return `1` si és buit, `0` si conté productes.
 */
int MRKT_isEmpty(MRKT_Market *market) {
    return (market->count == 0);
}

/**
 * Afegeix un producte al mercat.
 * @param market punter a MRKT_Market on afegir el producte
 * @param name nom del producte
 * @param price preu del producte
 * @return 1 si s'ha afegit correctament, 0 si no s'ha pogut afegir.
 */
int MRKT_addProduct(MRKT_Market *market, char *name, int price) {
    MRKT_Product product;
    product.name = strdup(name);
    product.price = price;

    market->products = (MRKT_Product *)realloc(market->products, sizeof(MRKT_Product) * (market->count + 1));
    if (market->products == NULL) return 0;
    market->products[market->count] = product;
    market->count++;
    return 1;
}

/**
 * Retorna el nom real d'un producte, si existeix.
 * @param market punter a MRKT_Market
 * @param product nom del producte a buscar
 * @return El nom ben escrit d'un producte (cerca CASE INSENSITIVE). `NULL` si no existeix.
 */
char *MRKT_getRealName(MRKT_Market *market, char *product) {
    for (int i = 0; i < market->count; i++) {
        if (!strcasecmp(product, market->products[i].name)) {
            return market->products[i].name;
        }
    }
    return NULL;
}

/**
 * Consulta el preu d'un producte a partir del seu nom
 * @param market punter a MRKT_Market del q es vol buscar
 * @param product_name nom del producte a consultar
 * @return preu del producte, -1 si no existeix cap producte amb el nom especificat.
 */
int MRKT_getProductPrice(MRKT_Market *market, char *product_name) {
    for (int i = 0; i < market->count; i++) {
        if (strcasecmp(market->products[i].name, product_name) == 0) {
            return market->products[i].price;
        }
    }
    return -1;
}

/**
 * Reinicia el mercat, eliminant tots els productes.
 * @param market punter a MRKT_Market a reiniciar
 * @return cap valor
 */
void MRKT_resetMarket(MRKT_Market *market) {
    for (int i = 0; i < market->count; i++) free(market->products[i].name);
    free(market->products);
    *market = MRKT_newMarket();
}