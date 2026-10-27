/**
 * Odysseus.c - Processos Odysseus
 */
#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
////// signals
#include <stdarg.h>
#include <signal.h>
#include <time.h>
////// threads
#include <pthread.h>

#include "../common/utils.h"

#define READ_ERROR "Error reading from file"
// comandes
#define PROMPT "\n$ "
#define CMD_CONNECT "CONNECT ITHACA"
#define CMD_LIST_VOYAGES "LIST VOYAGES"
#define CMD_ACCEPT "ACCEPT" // ACCEPT <#>
#define CMD_SAIL "SAIL" // SAIL <Island>
#define CMD_MAP "MAP"
#define CMD_LIST_MARKET "LIST MARKET"
#define CMD_BUY "BUY"   // BUY <product> <amount>
#define CMD_SELL "SELL" // SELL <product> <amount>
#define CMD_STATUS "STATUS"
#define CMD_DELIVER "DELILVER"
#define CMD_CLAIM "CLAIM"

#define COMMAND_OK "Command OK\n"

/// vars globals
int running = 1;

typedef struct {
    char *name;
    int amount; // en Kg
} Product;

typedef struct {
    char *files_path;
    char *name;
    // IP PORT Ithaca
    char *ithaca_ip;
    int ithaca_port;
    char *aeaea_ip;
    int aeaea_port;
    int money;
    int product_count;
    Product *products;
} Odysseus;

// comandes CASE INSENSITIVE

/**
 * @Purpose: Indica que el procés ha d'acabar quan rep una interrupció.
 * @Parameters: Cap.
 * @Return: No retorna cap valor.
 */
void handleSIGINT() {
    running = 0;
}

/**
 * @Purpose: Inicialitza els camps de la configuració d'Odysseus.
 * @Parameters: config = configuració que s'ha d'inicialitzar.
 * @Return: No retorna cap valor.
 */
void initConfig(Odysseus *config) {
    config->files_path = NULL;
    config->name = NULL;
    config->ithaca_ip = NULL;
    config->aeaea_ip = NULL;
    config->products = NULL;
}

/**
 * @Purpose: Allibera la memòria reservada per a la configuració.
 * @Parameters: config = configuració que s'ha d'alliberar.
 * @Return: No retorna cap valor.
 */
void freeConfig(Odysseus *config) {
    if (config->files_path != NULL) free(config->files_path);
    if (config->name != NULL) free(config->name);
    if (config->ithaca_ip != NULL) free(config->ithaca_ip);
    if (config->aeaea_ip != NULL) free(config->aeaea_ip);
    for (int i = 0; i < config->product_count; i++) free(config->products[i].name);
    if (config->products != NULL) free(config->products);
}

/**
 * @Purpose: Llegeix i valida la configuració d'Odysseus des d'un fitxer.
 * @Parameters: fd = descriptor del fitxer; config = estructura on es desa la
 *              configuració llegida.
 * @Return: 1 si la configuració és vàlida o 0 si hi ha un error.
 */
int loadConfig(int fd, Odysseus *config) {
    char *buffer;
    char *aux;
    
    initConfig(config);

    // file path
    config->files_path = UTILS_read_until(fd, '\n');
    if (config->files_path == NULL) {
        return 0;
    }
    // Nom
    config->name = UTILS_read_until(fd, ' ');
    if (config->name == NULL) {
        return 0;
    }
    // IP i PORT Ithaca
    config->ithaca_ip = UTILS_read_until(fd, ' ');
    if (config->ithaca_ip == NULL) {
        return 0;
    }
    buffer = UTILS_read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = UTILS_trimString(buffer);
        free(buffer);
        if (UTILS_isInteger(aux)) {
            config->ithaca_port = atoi(aux);
            free(aux);
        } else {
            return 0;
        }
    }

    // IP i PORT Aeaea
    config->aeaea_ip = UTILS_read_until(fd, ' ');
    if (config->aeaea_ip == NULL) {
        return 0;
    } 
    buffer = UTILS_read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = UTILS_trimString(buffer);
        free(buffer);
        if (UTILS_isInteger(aux)) {
            config->aeaea_port = atoi(aux);
            free(aux);
        } else {
            free(aux);
            return 0;
        }
    }

    buffer = UTILS_read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = UTILS_trimString(buffer);
        free(buffer);
        if (UTILS_isInteger(aux)) {
            config->money = atoi(aux);
            free(aux);
        } else {
            free(aux);
            return 0;
        }
    }
    buffer = UTILS_read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = UTILS_trimString(buffer);
        free(buffer);
        if (UTILS_isInteger(aux)) {
            config->product_count = atoi(aux);
            free(aux);
        } else {
            free(aux);
            return 0;
        }
    }

    ///TODO: llegir product_count productes
    config->products = (Product *)malloc(sizeof(Product) * config->product_count);
    for (int i = 0; i < config->product_count; i++) {
        
        // nom
        config->products[i].name = UTILS_read_until(fd, ' ');
        if (config->products[i].name == NULL) {
            return 0;
        }
        buffer = UTILS_read_until(fd, '\n');
        if (buffer == NULL) {
            return 0;
        } else {
            char *aux = UTILS_trimString(buffer);
            free(buffer);
            if (UTILS_isInteger(aux)) {
                config->products[i].amount = atoi(aux);
                free(aux);
            } else {
                free(aux);
                return 0;
            }
        }
    }
    return 1;
}

/**
 * @Purpose: Inicia Odysseus, processa les ordres de l'usuari i allibera els
 *          recursos abans d'acabar.
 * @Parameters: argc = nombre d'arguments; argv = arguments de la línia
 *              d'ordres.
 * @Return: 0 si acaba correctament o 1 si hi ha un error d'inici.
 */
int main(int argc, char **argv) {
    char *buffer;
    if (argc != 2) {
        asprintf(&buffer, "Usage: %s <config.dat>\n", argv[0]);
        print(buffer);
        free(buffer);
        return 1;
    }

    char *config_file = argv[1];

    signal(SIGINT, handleSIGINT);

    int fd = open(config_file, O_RDONLY);
    if (fd < 0) {
        asprintf(&buffer, "Cannot open configuration file '%s'\n", config_file);
        print(buffer);
        free(buffer);
        return 1;
    }

    Odysseus config;
    if (loadConfig(fd, &config) == 0) {
        freeConfig(&config);
        return 1;
    }
    close(fd);

    asprintf(&buffer, "Odysseus %s is ready to sail.\n", config.name);
    print(buffer);
    free(buffer);

    while (running) {
        print(PROMPT);

        char *command = UTILS_read_until(STDIN_FILENO, '\n');
        char *dup = strdup(command);
        free(command);
        command = UTILS_trimString(dup);
        free(dup);
        UTILS_toUpperCase(command);

        int arg_count;
        char **cmd_args = UTILS_splitString(command, &arg_count, ' ');

        char *buff;
        asprintf(&buff, "[debug] # args = %d\n", arg_count);
        print(buff);
        free(buff);

        if (arg_count == 0) {
            for (int i = 0; i < arg_count; i++) free(cmd_args[i]);
            free(cmd_args);
            free(command);
            continue;
        }

        if (!strcmp(cmd_args[0], "CONNECT")) {
            if (arg_count == 2 && !strcmp(cmd_args[1], "ITHACA")) {

                // CONNECT ITHACA
                print(COMMAND_OK);

            } else print("Unknown command\n");
        } else if (!strcmp(cmd_args[0], "LIST")) {
            if (arg_count == 2 && !strcmp(cmd_args[1], "VOYAGES")) {

                // LIST VOYAGES
                print(COMMAND_OK);

            } else if (arg_count == 2 && !strcmp(cmd_args[1], "MARKET")) {

                // LIST MARKET
                print(COMMAND_OK);

            } else {
                print("Unknown command\n");
            }
        } else if (!strcmp(cmd_args[0], CMD_ACCEPT)) {
            if (arg_count != 2 || (arg_count == 2 && !UTILS_isInteger(cmd_args[1]))) {
                print("Usage: ACCEPT <ID>");
            } else {

                // ACCEPT <ID>
                print(COMMAND_OK);

            }
        } else if (!strcmp(cmd_args[0], CMD_SAIL)) {
            if (arg_count != 2) {
                print("Usage: SAIL <Island>\n");
            } else {

                // SAIL <Island>
                print(COMMAND_OK);

            }
        } else if (!strcmp(cmd_args[0], CMD_BUY)) {
            if (arg_count != 3 || (arg_count == 3 && !UTILS_isInteger(cmd_args[2]))) {
                print("Usage: BUY <product> <amount>\n");
            } else {

                // BUY <product> <amount>
                print(COMMAND_OK);

            }
        } else if (!strcmp(cmd_args[0], CMD_SELL)) {
            if (arg_count != 3 || (arg_count == 3 && !UTILS_isInteger(cmd_args[2]))) {
                print("Usage: SELL <product> <amount>\n");
            } else {

                // SELL <product> <amount>
                print(COMMAND_OK);

            }
        } else if (arg_count == 1) {
            if (!strcmp(cmd_args[0], CMD_MAP)) {

                // MAP
                print(COMMAND_OK);

            } else if (!strcmp(cmd_args[0], CMD_STATUS)) {

                // STATUS
                print(COMMAND_OK);

            } else if (!strcmp(cmd_args[0], CMD_DELIVER)) {

                // DELIVER
                print(COMMAND_OK);

            } else if (!strcmp(cmd_args[0], CMD_CLAIM)) {

                // CMD_CLAIM
                print(COMMAND_OK);

            } else {
                print("Unknown command\n");
            }
        } else {
            print("Unknown command\n");
        }
        for (int i = 0; i < arg_count; i++) free(cmd_args[i]);
        free(cmd_args);

        free(command);
    }

    freeConfig(&config);

    return 0;
}

///TODO: cuadrar Ctrl+C