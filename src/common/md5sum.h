#ifndef _MD5SUM_H_
#define _MD5SUM_H_

/**
 * @Purpose: Calcula l'MD5 d'un fitxer.
 * @Parameters: path = ruta del fitxer.
 * @Return: Cadena de 32 caràcters o NULL si hi ha error.
 */
char *MD5SUM_calcula_md5(char *path);

#endif
