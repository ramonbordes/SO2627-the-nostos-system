#ifndef _MARKET_H_
#define _MARKET_H_

/* Un producte i el seu preu al mercat de l'illa actual. */
typedef struct {
    char *name; /* Nom del producte reservat dinàmicament. */
    int price;  /* Preu per unitat en or. */
} MRKT_Product;

/* Llista de mida dinàmica dels productes que ofereix l'illa actual. */
typedef struct {
    MRKT_Product *products; // Matriu de productes.
    int count;               // Nombre de productes de la matriu.
} MRKT_Market;

/**
 * @brief Crea un mercat buit.
 * @pre Cap.
 * @post El mercat retornat no conté cap producte.
 * @return Valor d'un mercat buit.
 */
MRKT_Market MRKT_newMarket(void);

/**
 * @brief Comprova si el mercat és buit.
 * @pre market apunta a un mercat inicialitzat.
 * @post El mercat no es modifica.
 * @param market Mercat que es consulta.
 * @return 1 si és buit, 0 altrament.
 */
int MRKT_isEmpty(MRKT_Market *market);

/**
 * @brief Afegeix un producte i el seu preu al mercat.
 * @pre market i name són vàlids; price no és negatiu.
 * @post Si l'operació té èxit, s'afegeix el producte al mercat.
 * @param market Mercat que es modifica.
 * @param name Nom del producte que s'ha de copiar.
 * @param price Preu per unitat en or.
 * @return 1 si l'operació té èxit, 0 si falla la reserva de memòria.
 */
int MRKT_addProduct(MRKT_Market *market, char *name, int price);

/**
 * @brief Cerca l'escriptura emmagatzemada d'un nom de producte sense distingir majúscules i minúscules.
 * @pre market i product són vàlids.
 * @post El mercat no es modifica.
 * @param market Mercat que es consulta.
 * @param product Nom del producte que s'ha de cercar.
 * @return Punter prestat al nom emmagatzemat, o NULL si el producte no hi és.
 */
char *MRKT_getRealName(MRKT_Market *market, char *product);

/**
 * @brief Consulta el preu d'un producte sense distingir majúscules i minúscules.
 * @pre market i product_name són vàlids.
 * @post El mercat no es modifica.
 * @param market Mercat que es consulta.
 * @param product_name Nom del producte que s'ha de cercar.
 * @return Preu per unitat, o -1 si el producte no hi és.
 */
int MRKT_getProductPrice(MRKT_Market *market, char *product_name);

/**
 * @brief Allibera els productes del mercat i el deixa buit.
 * @pre market apunta a un mercat inicialitzat.
 * @post S'alliberen tots els noms de producte i la matriu.
 * @param market Mercat que s'ha de reinicialitzar.
 * @return Cap valor.
 */
void MRKT_resetMarket(MRKT_Market *market);

#endif
