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

/// vars globals
int running;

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

void handleSIGINT() {
    ///TODO: frees i coses per ACABAR el programa
}

void initConfig(Odysseus *config) {
    config->files_path = NULL;
    config->name = NULL;
    config->ithaca_ip = NULL;
    config->aeaea_ip = NULL;
    config->products = NULL;
}

void freeConfig(Odysseus *config) {
    if (config->files_path != NULL) free(config->files_path);
    if (config->name != NULL) free(config->name);
    if (config->ithaca_ip != NULL) free(config->ithaca_ip);
    if (config->aeaea_ip != NULL) free(config->aeaea_ip);
    for (int i = 0; i < config->product_count; i++) free(config->products[i].name);
    if (config->products != NULL) free(config->products);
}

int loadConfig(int fd, Odysseus *config) {
    char *buffer;
    char *aux;
    
    initConfig(config);

    // file path
    config->files_path = read_until(fd, '\n');
    if (config->files_path == NULL) {
        return 0;
    }
    // Nom
    config->name = read_until(fd, ' ');
    if (config->name == NULL) {
        return 0;
    }
    // IP i PORT Ithaca
    config->ithaca_ip = read_until(fd, ' ');
    if (config->ithaca_ip == NULL) {
        return 0;
    }
    buffer = read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = trimString(buffer);
        free(buffer);
        if (isInteger(aux)) {
            config->ithaca_port = atoi(aux);
            free(aux);
        } else {
            return 0;
        }
    }

    // IP i PORT Aeaea
    config->aeaea_ip = read_until(fd, ' ');
    if (config->aeaea_ip == NULL) {
        return 0;
    } 
    buffer = read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = trimString(buffer);
        free(buffer);
        if (isInteger(aux)) {
            config->aeaea_port = atoi(aux);
            free(aux);
        } else {
            free(aux);
            return 0;
        }
    }

    buffer = read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = trimString(buffer);
        free(buffer);
        if (isInteger(aux)) {
            config->money = atoi(aux);
            free(aux);
        } else {
            free(aux);
            return 0;
        }
    }
    buffer = read_until(fd, '\n');
    if (buffer == NULL) {
        return 0;
    } else {
        aux = trimString(buffer);
        free(buffer);
        if (isInteger(aux)) {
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
        config->products[i].name = read_until(fd, ' ');
        if (config->products[i].name == NULL) {
            return 0;
        }
        buffer = read_until(fd, '\n');
        if (buffer == NULL) {
            return 0;
        } else {
            char *aux = trimString(buffer);
            free(buffer);
            if (isInteger(aux)) {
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
        print("caca de vaca :(\n");
        freeConfig(&config);
        return 1;
    }
    print("config ok :)\n");
    close(fd);

    ///TODO: Implementar intèrpret comandes

    freeConfig(&config);

    return 0;
}