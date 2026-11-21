#ifndef _MD5SUM_H_
#define _MD5SUM_H_

/*
 * @Purpose: Calcula l'MD5 d'un fitxer executant md5sum en un procés fill.
 * @Parameters: path = ruta del fitxer.
 * @Return: cadena de 32 caràcters (cal fer free) o NULL si hi ha error.
 */
char *calcula_md5(char *path);

#endif
