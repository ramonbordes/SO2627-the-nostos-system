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
#include "../lib/sphragis.h"
#include "terminal.h"
#include "navigation.h"

// comandes
#define MSG_COMMAND_OK "Command OK\n"
#define MSG_COMMAND_UNAVAIL "Command Unavailable\n"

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

typedef struct {
    int id;
    char *object;
    char *destination;  // Nom de la illa destí
    int reward;
} Voyage;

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
 * Llegeix i valida la configuració d'Odysseus des d'un fitxer.
 * @param fd FD del fitxer de configuració
 * @param config estructura `Odysseus` on es desa la configuració llegida.
 * @return `1` si la configuració és vàlida o `0` si hi ha un error.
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
 * Executa la comanda CONNECT ITHACA
 * @param socket_fd File Descriptor del socket on escolta connexions Ithaca
 * @param odysseus_name string amb el nom d'aquest proces Odysseus
 * @return `1` si s'ha connectat a Ithaca bé, Sino `0`.
 */
int connectIthaca(int socket_fd, char *odysseus_name) {
    COMM_sendMessage(socket_fd, COMM_CONNECT, 0x00, odysseus_name);

    COMM_Message msg;
    int bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes == -1) {
        print("[error] Communication error\n");
        return 0;
    }

    if (msg.type == COMM_CONNECT && msg.flags == COMM_RESPONSE) {
        print("Connected to Ithaca\n");
        return 1;
    } else {
        // msg.flags == COMM_RESPONSE_ERR
        char *buffer;
        asprintf(&buffer, "[error] %s\n", msg.data);
        print(buffer);
        free(buffer);
        return 0;
    }
}

/**
 * Fa la descinnexió d'Ithaca segons el protocol de comunicació i tanca el socket
 * @param socket_fd FD del socket d'Ithaca
 * @return `1` si s'ha pogut desconnectar, `0` si no s'ha desconnectat.
 */
int disconnectIthaca(int socket_fd) {
    char *buffer;

    COMM_sendMessage(socket_fd, COMM_DISCONNECT, 0x00, "");

    COMM_Message msg;
    int bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes == -1) {
        print("[error] Communication error\n");
    }

    if (msg.type != COMM_DISCONNECT) {
        asprintf(&buffer, "[error] Message type 0x%02x unrecognized\n", msg.type);
        print(buffer);
        free(buffer);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, "[error] Response error with flags 0x%02x\n", msg.flags);
        print(buffer);
        free(buffer);
        return 0;
    }

    close(socket_fd);
    return 1;
}

void parseVoyageData(Voyage *v, char *raw_data) {
    int num_splits;
    char **split_data = UTILS_splitString(raw_data, &num_splits, '&');

    v->id = atoi(split_data[1]);
    v->object = split_data[2];
    v->destination = split_data[3];
    v->reward = atoi(split_data[4]);

    free(split_data[0]);
    free(split_data[1]);
}

/**
 * Allibera la memòria dinàmica dels camps `object` i `destination` d'un struct `Voyage`
 * @param voyage Voyage a alliberar
 */
void freeVoyage(Voyage voyage) {
    free(voyage.object);
    free(voyage.destination);
}

int getListVoyagesResponse(int ithaca_socket, Voyage **voyages) {
    char *buffer;

    COMM_Message msg;

    int index = -1;
    int total = 0;

    *voyages = NULL;
    int voyage_count = 0;
    
    do {
        int bytes_read = COMM_recieveMsg(ithaca_socket, &msg);
        if (bytes_read <= 0) {
            print("[error] Read error. Truncating voyage list\n");
            break;
        }
        if (msg.type != COMM_LIST_VOYAGES) {
            asprintf(&buffer, "[error] Message type 0x%02x unrecognized\n", msg.type);
            print(buffer);
            free(buffer);
            break;
        }
<<<<<<< Updated upstream
        if ((msg.flags & COMM_ERROR) != 0){
=======
        if (msg.flags & COMM_ERROR) {
>>>>>>> Stashed changes
            asprintf(&buffer, "[error] Response error with flags 0x%02x\n", msg.flags);
            print(buffer);
            free(buffer);
            break;
        }

        //debug
        asprintf(&buffer, "[debug] trama: <%s>\n", msg.data);
        print(buffer);
        free(buffer);

        // parseja resposta
        int num_splits;
        char **split_data = UTILS_splitString(msg.data, &num_splits, '&');
        if (split_data == NULL) {
            print("[error] Memory error\n");
            break;
        }
        if (num_splits != 6) {
            print("[error] Response format error\n");
            break;
        }

        // (allibera sobre la marxa els splits q no es necessiten)
        index = atoi(split_data[0]);
        free(split_data[0]);
        total = atoi(split_data[1]);
        free(split_data[1]);

        asprintf(&buffer, "[debug] index[%d] total[%d]\n", index, total);
        printf(buffer);
        free(buffer);

        Voyage v;
        v.id = atoi(split_data[2]);
        free(split_data[2]);
        v.object = split_data[3];
        v.destination = split_data[4];
        v.reward = atoi(split_data[5]);
        free(split_data[5]);

        if (*voyages == NULL) {
            *voyages = (Voyage *)malloc(sizeof(Voyage) * total);
            if (*voyages == NULL) {
                print("[error] Memory error v2\n");
                break;
            }
        }
        (*voyages)[voyage_count++] = v;
        
        free(split_data);
        split_data = NULL;

    } while (index != total);

    asprintf(&buffer, "[debug] index=%d, total=%d, voyage_count=%d\n", index, total, voyage_count);
    print(buffer);
    free(buffer);

    return voyage_count;
}

void printVoyagesList(Voyage *voyages, int num_voyages) {
    char *buffer;

    print("--- AVAILABLE VOYAGES ---\n");
    for (int i = 0; i < num_voyages; i++) {
        asprintf(&buffer, "%d. %s\t-> %s\t[%04d]\n", voyages[i].id, voyages[i].object, voyages[i].destination, voyages[i].reward);
        print(buffer);
        free(buffer);
    }
}

/**
 * main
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

    int ithaca_socket = -1;
    int ithaca_connected = 0;

    Voyage current_voyage;
    int voyage_set = 0;

    int island_socket = -1;
    int docked = 0;

    NAV_Map map = NAV_newMap();
    NAV_addIsland(&map, "Aeaea", config.aeaea_ip, config.aeaea_port);//TODO: pulir funcions / returns comprovacions reallocs

    while (running) {
        char *command = TERM_getCommand();
        if (command == NULL) break;

        int arg_count;
        char **cmd_args;
        int option = TERM_parseCommand(command, &arg_count, &cmd_args);

        if (arg_count == 0) {
            if (cmd_args != NULL) free(cmd_args);
            free(command);
            continue;
        }

        COMM_Message msg;

        switch (option) {
            case OPTN_CONNECT_ITHACA:
                //print(MSG_COMMAND_OK);
                if (!ithaca_connected) {
                    ithaca_socket = COMM_clientConnectSocket(config.ithaca_ip, config.ithaca_port);
                    if (ithaca_socket == -1) {
                        asprintf(&buffer, "[error] Can't connect to Ithaca on %s:%d\n", config.ithaca_ip, config.ithaca_port);
                        print(buffer);
                        free(buffer);
                        continue;
                    }
                    // socket connectat

                    ithaca_connected = connectIthaca(ithaca_socket, config.name);
                    //if (ithaca_connected) print("Connected to Ithaca.\n");
                } else {
                    print("[error] Already connected to Ithaca\n");
                }
                break;

            case OPTN_LIST_VOYAGES:
                if (!ithaca_connected) {
                    print(MSG_COMMAND_UNAVAIL);
                    continue;
                }
                //print(MSG_COMMAND_OK);
                COMM_sendMessage(ithaca_socket, COMM_LIST_VOYAGES, 0x00, "");

                // va fent read()s dels voyages de ithaca
                Voyage *voyages = NULL;
                int num_voyages = getListVoyagesResponse(ithaca_socket, &voyages);
                
                // mostra voyages per pantalla
                printVoyagesList(voyages, num_voyages);

                for (int i = 0; i < num_voyages; i++) freeVoyage(voyages[i]);
                free(voyages);
                voyages = NULL;

                break;

            case OPTN_ACCEPT:
                if (!ithaca_connected) {
                    print(MSG_COMMAND_UNAVAIL);
                    continue;
                }
                // command ok

                int voyage_id = atoi(cmd_args[1]);

                asprintf(&buffer, "%d", voyage_id);
                COMM_sendMessage(ithaca_socket, COMM_ACCEPT, 0x00, buffer);
                free(buffer);
                if (COMM_recieveMsg(ithaca_socket, &msg) == -1) {
                    print("[debug] CACA error read()");
                    continue;
                }
                if (msg.type != COMM_ACCEPT) {
                    ///TODO:
                    asprintf(&buffer, "[debug] ERROR %s\n", (char *)msg.data);
                    print(buffer);
                    free(buffer);
                    break;
                }
                if (msg.flags != COMM_RESPONSE) {
                    ///TODO:
                    asprintf(&buffer, "[debug] ERROR %s\n", (char *)msg.data);
                    print(buffer);
                    free(buffer);
                    break;
                }
                asprintf(&buffer, "[debug] response = <%s>\n", msg.data);
                print(buffer);
                free(buffer);

                parseVoyageData(&current_voyage, msg.data);
                voyage_set = 1;

                asprintf(&buffer, "Voyage %d accepted.\nDestination: %s.\n", current_voyage.id, current_voyage.destination);
                print(buffer);
                free(buffer);

                break;

            case OPTN_SAIL:
                if (!voyage_set) {
                    print(MSG_COMMAND_UNAVAIL);
                    continue;
                }
                char *destination = cmd_args[1];

                if (ithaca_connected) {
                    ithaca_connected = !disconnectIthaca(ithaca_socket);
                    if (ithaca_connected) continue;
                }

                if (docked) {
                    close(island_socket);
                    docked = 0;
                }

                // mirar en les adjacent
                
                //print(MSG_COMMAND_OK);


                


                break;

            case OPTN_MAP:
                print(MSG_COMMAND_OK);
                break;

            case OPTN_LIST_MARKET:
                print(MSG_COMMAND_OK);
                break;

            case OPTN_BUY:
                if (!docked) {

                }
                print(MSG_COMMAND_OK);
                break;

            case OPTN_SELL:
                print(MSG_COMMAND_OK);
                break;

            case OPTN_STATUS:
                print(MSG_COMMAND_OK);
                break;

            case OPTN_DELIVER:
                print(MSG_COMMAND_OK);
                break;

            case OPTN_CLAIM:
                print(MSG_COMMAND_OK);
                break;
        }

        for (int i = 0; i < arg_count; i++) free(cmd_args[i]);
        free(cmd_args);
        free(command);
    }

    freeConfig(&config);

    return 0;
}