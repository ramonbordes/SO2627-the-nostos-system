#ifndef _TERMINAL_H_
#define _TERMINAL_H_

#define PROMPT "\n$ "
#define OPTN_UNKNOWN -1
#define OPTN_CONNECT_ITHACA 0
#define OPTN_LIST_VOYAGES 1
#define OPTN_ACCEPT 2   // ACCEPT <#>
#define OPTN_SAIL 3     // SAIL <Island>
#define OPTN_MAP 4
#define OPTN_LIST_MARKET 5
#define OPTN_BUY 6      // BUY <product> <amount>
#define OPTN_SELL 7     // SELL <product> <amount>
#define OPTN_STATUS 8
#define OPTN_DELIVER 9
#define OPTN_CLAIM 10

/**
 * Mostra el prompt i demana a l'usuari que entri una comanda
 * @return input de l'usuari (pot ser NULL si s'ha interromput la lectura)
 */
char *TERM_getCommand();

/**
 * Parseja una comanda entrada per la terminal, comprova la seva validesa i retorna la opció corresponent
 * @return id de comanda
 */
int TERM_parseCommand(char *cmd, int *arg_count, char ***cmd_args);

#endif