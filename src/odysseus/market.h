/***********************************************
*
* @Purpose: Modul Market gestiona les dades del mercat d'una illa visitada per odysseus per facilitar saber els preus
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef _MARKET_H_
#define _MARKET_H_


typedef struct {
    char *name;     //Nom del producte reservat dinàmicament. 
    int price;      //Preu per unitat en or. 
} MRKT_Product;

typedef struct {
    MRKT_Product *products; // Matriu de productes.
    int count;               // Nombre de productes de la matriu.
} MRKT_Market;

/**
 * Crea un mercat buit.
 *
 * @return Valor d'un mercat buit.
 */
MRKT_Market MRKT_newMarket(void);

/**
 * Comprova si el mercat és buit.
 * @param market Mercat que es consulta.
 * @return 1 si és buit, 0 altrament.
 */
int MRKT_isEmpty(MRKT_Market *market);

/**
 * Afegeix un producte i el seu preu al mercat.
 * @param market Mercat que es modifica.
 * @param name Nom del producte que s'ha de copiar.
 * @param price Preu per unitat en or.
 * @return 1 si l'operació té èxit, 0 si falla la reserva de memòria.
 */
int MRKT_addProduct(MRKT_Market *market, char *name, int price);

/**
 * Cerca l'escriptura emmagatzemada d'un nom de producte sense distingir majúscules i minúscules.
 * @param market Mercat que es consulta.
 * @param product Nom del producte que s'ha de cercar.
 * @return Punter prestat al nom emmagatzemat, o NULL si el producte no hi és.
 */
char *MRKT_getRealName(MRKT_Market *market, char *product);

/**
  Consulta el preu d'un producte sense distingir majúscules i minúscules.
 * @param market Mercat que es consulta.
 * @param product_name Nom del producte que s'ha de cercar.
 * @return Preu per unitat, o -1 si el producte no hi és.
 */
int MRKT_getProductPrice(MRKT_Market *market, char *product_name);

/**
 * Allibera els productes del mercat i el deixa buit.
 * 
 * @param market Mercat que s'ha de reinicialitzar.
 * @return Cap valor.
 */
void MRKT_resetMarket(MRKT_Market *market);

#endif
