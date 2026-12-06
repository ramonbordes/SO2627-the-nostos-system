/***********************************************
*
* @Purpose: Modul Terminal per parsejar les comandes de la terminal d'Odysseus
* @Author/s: Ona Brusi i Casadevall, Ramon Alfred Bordes Margalet
* @Creation date: 13/10/2026
* @Last modification date: 06/12/2026
*
************************************************/
#ifndef _TERMINAL_H_
#define _TERMINAL_H_

#include "../common/utils.h"

#define OPTN_UNKNOWN -1
#define OPTN_CONNECT_ITHACA 0   // CONNECT ITHACA
#define OPTN_LIST_VOYAGES 1     // LIST VOYAGES
#define OPTN_ACCEPT 2   // ACCEPT <#>
#define OPTN_SAIL 3     // SAIL <Island>
#define OPTN_MAP 4      // MAP
#define OPTN_LIST_MARKET 5  // LIST MARKET
#define OPTN_BUY 6      // BUY <product> <amount>
#define OPTN_BUY_MAP 7  // BUY MAP 1
#define OPTN_SELL 8     // SELL <product> <amount>
#define OPTN_STATUS 9   // STATUS
#define OPTN_DELIVER 10 // DELIVER
#define OPTN_CLAIM 11   // CLAIM

/**
 * Mostra el prompt i demana a l'usuari que entri una comanda
 * @return input de l'usuari (pot ser NULL si s'ha interromput la lectura)
 */
char *TERM_getCommand();

/**
 * Parseja una comanda entrada per la terminal, comprova la seva validesa i retorna la opció corresponent
 * @param cmd input del usuari sense processar
 * @param arg_count `int *` on s'assigna el # d'arguments (delimitats per espais) del input `cmd`
 * @param cmd_args punter a un array de punters que s'emplena amb els diferents arguments separats del input (es reserva memòria)
 * @return id de comanda (constants OPTN_<COMMAND>) OPTN_UNKNOWN si no es reconeix la comanda.
 */
int TERM_parseCommand(char *cmd, int *arg_count, char ***cmd_args);

#endif