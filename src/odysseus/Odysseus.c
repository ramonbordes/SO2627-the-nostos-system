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
#include "../common/communication.h"
#include "terminal.h"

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

/**
 * Handler del signal Ctrl+C
 */
void handleSIGINT() {
    // Tanca el FD 0 per deixar d'esperar l'ENTER
    close(STDIN_FILENO);
    print("\n");
    running = 0;
}
/**
 * Handler del SIGALRM
 */
void handleSIGALRM() {
    ///TODO:
}


/**
 * Inicialitza els camps de la configuració d'Odysseus.
 * @param config struct Odysseus on es guardara la config
 */
void initConfig(Odysseus *config) {
    config->files_path = NULL;
    config->name = NULL;
    config->ithaca_ip = NULL;
    config->aeaea_ip = NULL;
    config->products = NULL;
}

/**
 * Allibera la memòria reservada per a la configuració.
 * @param config configuració que s'ha d'alliberar.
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
    signal(SIGALRM, handleSIGALRM);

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
        char *command = TERM_getCommand();
        if (command == NULL) break;

        int arg_count;
        char **cmd_args;
        int option = TERM_parseCommand(command, &arg_count, &cmd_args);

        if (arg_count == 0) {
            for (int i = 0; i < arg_count; i++) free(cmd_args[i]);
            free(cmd_args);
            free(command);
            continue;
        }

        switch (option) {
            case OPTN_CONNECT_ITHACA:
            print(COMMAND_OK);
            break;
            case OPTN_LIST_VOYAGES:
            print(COMMAND_OK);
            break;
            case OPTN_ACCEPT:
            print(COMMAND_OK);
            break;
            case OPTN_SAIL:
            print(COMMAND_OK);
            break;
            case OPTN_MAP:
            print(COMMAND_OK);
            break;
            case OPTN_LIST_MARKET:
            print(COMMAND_OK);
            break;
            case OPTN_BUY:
            print(COMMAND_OK);
            break;
            case OPTN_SELL:
            print(COMMAND_OK);
            break;
            case OPTN_STATUS:
            print(COMMAND_OK);
            break;
            case OPTN_DELIVER:
            print(COMMAND_OK);
            break;
            case OPTN_CLAIM:
            print(COMMAND_OK);
            break;
            default:    
            // OPTN_UNKNOWN
            break;
        }

        for (int i = 0; i < arg_count; i++) free(cmd_args[i]);
        free(cmd_args);
        free(command);
    }

    freeConfig(&config);

    return 0;
}