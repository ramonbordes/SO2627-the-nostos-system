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
#include <stdint.h>
////// signals
#include <stdarg.h>
#include <signal.h>
#include <time.h>

#include "../common/utils.h"
#include "../common/communication.h"
#include "../common/transfer.h"
//#include "../lib/sphragis.h"
#include "terminal.h"
#include "navigation.h"
#include "market.h"
#include "stock.h"

#define STR_ITHACA "Ithaca"
#define STR_AEAEA "Aeaea"
#define STR_MAP "MAP"

// missatges
#define MSG_USAGE "Usage: ./Odysseus <config.dat>\n"
#define MSG_COMMAND_OK "Command OK\n"
#define MSG_COMMAND_UNAVAIL "Command Unavailable\n"
#define MSG_SOCKET_ERROR "Communication error. Disconnecting...\n"

#define MSG_SAILING_TO "Sailing to %s...\n"
#define MSG_CANT_SAIL "We can't sail to %s from here...\n"
#define MSG_CONNECTED_TO "Connected to %s.\n"

#define MSG_HARBOR_FULL "The harbor is full. We drop anchor and wait.\n"
#define MSG_CONSUME_RATION "\n>>> The crew consumes another ration.\n"
#define MSG_EXHAUSTED_PROVISIONS "\nThe crew has run out of provisions.\n"

#define MSG_ACCESS_GRANTED "%s has granted access to the port.\n"
#define MSG_BOUGHT_PRODUCT "Bought %d kg of %s for %d gold\n"
#define MSG_BOUGHT_MAP "Bought the map of %s for %d gold.\nNew routes have been charted.\n"
#define MSG_FULL_MAP "This island has no new routes to chart...\n"
#define MSG_SOLD_PRODUCT "Sold %d kg of %s for %d gold.\n"

#define MSG_DELIVERING_OBJ "Delivering %s to %s...\n"
#define MSG_STAMPING_OBJ "Object transfered correctly.\n\n%s is stamping the object...\n"
#define MSG_STAMP_RECIEVED "Stamped object recieved.\n\n"
#define MSG_MARK_OBTAINED "Delivery completed.\nThe mark of %s has been obtained.\n"

#define MSG_PRESENTING_OBJ "Presenting the stamped %s...\n"
#define MSG_GLYPH_VERIFIED "Glyph of %s verified.\n\n"
#define MSG_VOYAGE_COMPLETED "Voyage %d completed.\n"
#define MSG_REWARDED "Reward recieved: %d gold.\n"

#define MSG_RESPONSE_ERR "ERROR: %s\n(flags 0x%02X)\n"
#define MSG_TYPE_ERR "ERROR: Communication error. Unexpected messge type 0x%02X\n"

#define LOCATION_UNKNOWN 0
#define LOCATION_ITHACA 1
#define LOCATION_ISLAND 2

typedef struct {
    char *files_path;
    char *name;
    // IP i Port Ithaca
    char *ithaca_ip;
    int ithaca_port;
    // IP i Port Aeaea
    char *aeaea_ip;
    int aeaea_port;
} OdysseusConfig;

typedef struct {
    int id;
    char *object;
    char *destination;  // Nom de la illa destí
    int reward;
} Voyage;

typedef struct {
    Voyage voyage;
    char *obj_filename;
    int is_set;
} VoyageData;

STOCK_OdysseusStock odysseus_stock;
int running = 1;
int island_socket;  // socket illa
int location = LOCATION_UNKNOWN;

/**
 * Handler del signal Ctrl+C
 */
void handleSIGINT() {
    // Tanca el FD 0 per deixar d'esperar l'ENTER
    //todo: tancar sockets oberts (sino es pot quedar bloquejat en un read())
    close(STDIN_FILENO);
    print("\n");
    if (location != LOCATION_UNKNOWN) close(island_socket);
    //location == LOCATION_UNKNOWN; ???
    running = 0;
}

/**
 * Handler del SIGALRM
 */
void handleSIGALRM() {
    alarm(5);

    char *buffer;
    if (STOCK_consumeRation(&odysseus_stock) == STOCK_NO_PROVISIONS) {
        print(MSG_EXHAUSTED_PROVISIONS);
        asprintf(&buffer, "Odysseus %s has been lost at sea.\n", odysseus.name);
        print(buffer);
        free(buffer);

        alarm(0);
        raise(SIGINT);///TODO: aixo esta ben fet??
        return;
    }

    int provisions = STOCK_getTotalProvisions(&odysseus_stock);
    print(MSG_CONSUME_RATION);
    asprintf(&buffer, "Provisions remaining: %d kg\n", provisions);
    print(buffer);
    free(buffer);
}


/**
 * Inicialitza els camps de la configuració d'Odysseus.
 * @param config struct Odysseus on es guardara la config
 */
void initConfig(OdysseusConfig *config) {
    config->files_path = NULL;
    config->name = NULL;
    config->ithaca_ip = NULL;
    config->aeaea_ip = NULL;
}

/**
 * Allibera la memòria reservada per a la configuració.
 * @param config configuració que s'ha d'alliberar.
 */
void freeConfig(OdysseusConfig *config) {
    if (config->files_path != NULL) free(config->files_path);
    if (config->name != NULL) free(config->name);
    if (config->ithaca_ip != NULL) free(config->ithaca_ip);
    if (config->aeaea_ip != NULL) free(config->aeaea_ip);
}

/**
 * Llegeix i valida la configuració d'Odysseus des d'un fitxer.
 * @param fd FD del fitxer de configuració
 * @param config estructura `Odysseus` on es desa la configuració llegida.
 * @return `1` si la configuració és vàlida o `0` si hi ha un error.
 */
int loadConfig(int fd, OdysseusConfig *config) {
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
    return 1;
}

/**
 * Executa la comanda CONNECT ITHACA
 * @param socket_fd File Descriptor del socket on escolta connexions Ithaca
 * @param odysseus_name string amb el nom d'aquest proces Odysseus
 * @return `1` si s'ha connectat a Ithaca bé, Sino `0`.
 */
int connectIthaca(int socket_fd, char *odysseus_name) {
    char *buffer;

    int bytes = COMM_sendMessage(socket_fd, COMM_CONNECT, 0x00, odysseus_name);
    if (bytes <= 0) {
        print("[debug] Communication error\n");
        return 0;
    }
    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("[debug] Communication error\n");
        return 0;
    }

    if (msg.type != COMM_CONNECT) {
        asprintf(&buffer, MSG_TYPE_ERR, msg.type);
        print(buffer);
        free(buffer);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return 0;
    }
    // tot OK

    return 1;
}

/**
 * Fa el "handshake" amb la illa i espera a que obri el port
 * @param socket_fd File Descriptor del socket on escolta la illa
 * @param odysseus_name string amb el nom d'aquest proces Odysseus
 * @return `1` si s'ha connectat bé, Sino `0`.
 */
int connectAndWaitIsland(int socket_fd, char *odysseus_name) {
    char *buffer;
    int bytes;

    bytes = COMM_sendMessage(socket_fd, COMM_DOCK, 0x00, odysseus_name);
    if (bytes <= 0) {
        print("[debug] Communication error\n");
        return 0;
    }
    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("[debug] Communication error\n");
        return 0;
    }
    if (msg.type != COMM_DOCK) {
        asprintf(&buffer, MSG_TYPE_ERR, msg.type);
        print(buffer);
        free(buffer);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return 0;
    }
    
    if (!strcmp(msg.data, COMM_DATA_WAIT)) {
        alarm(5);   // Comença la espera
        print(MSG_HARBOR_FULL);

        // Es quedarà bloquejat esperant el DOCK
        if (COMM_recieveMsg(socket_fd, &msg) <= 0) {
            print("Communication error\n");
            alarm(0);
            return 0;
        }
        if (msg.type != COMM_DOCK) {
            asprintf(&buffer, MSG_TYPE_ERR, msg.type);
            print(buffer);
            free(buffer);
            alarm(0);
            return 0;
        }
        if (msg.flags != COMM_RESPONSE) {
            asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
            print(buffer);
            free(buffer);
            alarm(0);
            return 0;
        }
    }
    // ... si el primer ja és DOCKED o després de l'espera
    if (!strcmp(msg.data, COMM_DATA_DOCKED)) {
        alarm(0);
        return 1;
    } else {
        print("Protocol error!\n");
        alarm(0);
        return 0;
    }

    return 1;
}

/**
 * Fa la descinnexió d'Ithaca segons el protocol de comunicació i tanca el socket
 * @param socket_fd FD del socket d'Ithaca
 * @param island_name nom de la Illa de la q es vol marxar
 * @return `1` si s'ha pogut desconnectar, `0` si no s'ha desconnectat.
 */
int exitIsland(int socket_fd, char *island_name) {
    char *buffer;
    int bytes;

    asprintf(&buffer, "Leaving %s...\n", island_name);
    print(buffer);
    free(buffer);

    uint8_t msg_type = strcmp(island_name, STR_ITHACA) == 0 ? COMM_DISCONNECT : COMM_SAIL;
    bytes = COMM_sendMessage(socket_fd, msg_type, 0x00, "");
    if (bytes <= 0) {
        print("ERROR: Can't leave island\n.");
        return 0;
    }
    
    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("ERROR: Can't leave island\n.");
        return 0;
    }

    if (msg.type != msg_type) {
        asprintf(&buffer, MSG_TYPE_ERR, msg.type);
        print(buffer);
        free(buffer);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return 0;
    }

    close(socket_fd);
    return 1;
}

/**
 * Allibera la memòria dinàmica dels camps `object` i `destination` d'un struct `Voyage`
 * @param voyage Voyage a alliberar
 */
void freeVoyage(Voyage voyage) {
    free(voyage.object);
    free(voyage.destination);
    free(voyage.obj_filename);
}

/**
 * Accepta una missió segons el protocol amb Ithaca
 * @param socket fd del socket a Ithaca
 * @param voyage_id ID del viatge a acceptar
 * @param v_data punter a struct VoyageData on es guardaran les dades de la missio
 * @return `void`. Seteja el flag v_data.is_set si la missió s'ha acceptat correctament, sino el posa a 0
 */
void acceptVoyage(int socket, int voyage_id, VoyageData *v_data) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, "%d", voyage_id);
    COMM_sendMessage(socket, COMM_ACCEPT, 0x00, buf);
    free(buf);

    if (COMM_recieveMsg(socket, &msg) <= 0) {
        print(MSG_SOCKET_ERROR);
        // TODO tancar socket
        v_data->is_set = 0;
        return;
    }
    if (msg.type != COMM_ACCEPT) {
        asprintf(&buf, MSG_TYPE_ERR, msg.type);
        print(buf);
        free(buf);
        v_data->is_set = 0;
        return;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buf);
        free(buf);
        v_data->is_set = 0;
        return;
    }
    // OK&<id>&<Object>&<Destination>&<Reward>

    v_data->obj_filename = TRANSFER_recv(socket, odysseus.files_path, TRANS_TAG_OBJECT);
    if (voyage->obj_filename == NULL) {
        print("Error accepting Object for the voyage!\n");
        freeVoyage(*voyage);
        voyage->is_set = 0;
        return;
    }

    voyage->is_set = 1;
    return 1;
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
            print("[debug] Read error. Truncating voyage list\n");
            break;
        }
        if (msg.type != COMM_LIST_VOYAGES) {
            asprintf(&buffer, MSG_TYPE_ERR, msg.type);
            print(buffer);
            free(buffer);
            break;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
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
            print("[debug] Memory error\n");
            break;
        }
        if (num_splits != 6) {
            print("[debug] Response format error\n");
            UTILS_freeStrings(split_data, num_splits);
            break;
        }

        index = atoi(split_data[0]);
        total = atoi(split_data[1]);

        asprintf(&buffer, "[debug] index[%d] total[%d]\n", index, total);
        print(buffer);
        free(buffer);

        Voyage v;
        v.id = atoi(split_data[2]);
        v.object = strdup(split_data[3]);
        v.destination = strdup(split_data[4]);
        v.reward = atoi(split_data[5]);

        if (*voyages == NULL) {
            *voyages = (Voyage *)malloc(sizeof(Voyage) * total);
            if (*voyages == NULL) {
                print("[debug] Memory error v2\n");
                UTILS_freeStrings(split_data, num_splits);
                break;
            }
        }
        (*voyages)[voyage_count++] = v;
        
        UTILS_freeStrings(split_data, num_splits);
        split_data = NULL;

    } while (index < total);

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

int canSailTo(char *src_name, char *dest_name, NAV_Map *map) {
    if (!strcmp(src_name, STR_ITHACA)) {
        // a Ithaca
        if (!strcmp(dest_name, STR_AEAEA)) return 1;
        else return 0;
    } else {
        // a Island genèrica
        if (NAV_isAdjacent(map, src_name, dest_name)) return 1;
        else return 0;
    }
    return 0;
}

int performSail(char *odysseus_name, char *dest_name, NAV_Map *map) {
    char *buf;

    asprintf(&buf, MSG_SAILING_TO, dest_name);
    print(buf);
    free(buf);

    char *ip = NAV_getIP(map, dest_name);
    int port = NAV_getPort(map, dest_name);

    int socket = COMM_clientConnectSocket(ip, port);
    if (socket == -1) {
        asprintf(&buf, "Can't connect to %s on %s:%d\n", dest_name, ip, port);
        print(buf);
        free(buf);
        return -1;
    }

    asprintf(&buf, MSG_CONNECTED_TO, dest_name);
    print(buf);
    free(buf);

    if (!connectAndWaitIsland(socket, odysseus_name)) {
        close(socket);
        location = LOCATION_UNKNOWN;
        return -1;
    }

    asprintf(&buf, MSG_ACCESS_GRANTED, dest_name);
    print(buf);
    free(buf);

    return socket;
}

int performListMarket(int socket_fd, char *island_name, MRKT_Market *market) {
    char *buffer;
    
    if (COMM_sendMessage(socket_fd, COMM_LIST_MARKET, 0x00, "") == -1) {
        return -1;
    }

    char *aux = strdup(island_name);
    UTILS_toUpperCase(aux);
    asprintf(&buffer, "--- %s MARKET ---\n", aux);
    free(aux);
    print(buffer);
    free(buffer);

    COMM_Message msg;

    int index = -1;
    int total = 0;

    MRKT_resetMarket(market);

    do {
        int bytes = COMM_recieveMsg(socket_fd, &msg);
        if (bytes <= 0) {
            print("ERROR: Communication error. Truncating market list.\n");
            return -1;
        }
        if (msg.type != COMM_LIST_MARKET) {
            asprintf(&buffer, MSG_TYPE_ERR, msg.type);
            print(buffer);
            free(buffer);
            return 0;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
            print(buffer);
            free(buffer);
            return 0;
        }

        int num_splits;
        char **split_data = UTILS_splitString(msg.data, &num_splits, '&');
        if (num_splits != 5) {
            print("ERROR: Response format error. Skipping entry.\n");
            UTILS_freeStrings(split_data, num_splits);
            continue;
        }

        index = atoi(split_data[0]);
        total = atoi(split_data[1]);

        char *name = split_data[2];
        int amount = atoi(split_data[3]);
        int price = atoi(split_data[4]);

        // mostra item de la llista
        if (strcmp(name, STR_MAP) != 0) asprintf(&buffer, "%-32s%4d kg %4d gold/kg\n", name, amount, price); // 36
        else asprintf(&buffer, "%-32s        %4d gold\n", name, price);
        print(buffer);
        free(buffer);

        MRKT_addProduct(market, name, price);

        UTILS_freeStrings(split_data, num_splits);
    } while (index < total);

    return 0;
}

void performBuyProduct(int socket_fd, char *product, int amount, Odysseus *odysseus, MRKT_Market *market) {
    char *buffer;
    int bytes;

    int total_price = MRKT_getProductPrice(market, product) * amount;
    if (total_price > odysseus->gold) {
        asprintf(&buffer, "ERROR: Cannot buy %s x%d (%d gold). Not enough gold!\n", product, amount, total_price);
        print(buffer);
        free(buffer);
        return;
    }

    asprintf(&buffer, "%s&%d", product, amount);   // <product>&<amount>
    bytes = COMM_sendMessage(socket_fd, COMM_BUY, 0x00, buffer);
    free(buffer);
    if (bytes == -1) {
        print("ERROR\n");
        close(socket_fd);
        location = LOCATION_UNKNOWN;
        return;
    }

    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("ERROR\n");
        close(socket_fd);
        location = LOCATION_UNKNOWN;
        return;
    }
    if (msg.type != COMM_BUY) {
        asprintf(&buffer, MSG_TYPE_ERR, msg.type);
        print(buffer);
        free(buffer);
        return;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return;
    }

    // OK&<product>&<amount>&<cost>
    int split_count;
    char **splits = UTILS_splitString(msg.data, &split_count, '&');
    if (split_count != 4) {
        UTILS_freeStrings(splits, split_count);
        return;
    }
    
    char *final_product = splits[1];
    int final_amount = atoi(splits[2]);
    int final_cost = atoi(splits[3]);

    addProduct(odysseus, final_product, final_amount, final_cost);
    
    asprintf(&buffer, MSG_BOUGHT_PRODUCT, final_amount, final_product, final_cost);
    print(buffer);
    free(buffer);

    UTILS_freeStrings(splits, split_count);
    return;
}

void sellProduct(int socket_fd, char *product_name, int sell_amount, Odysseus *odysseus) {
    char *buffer;
    char *aux;
    
    // Busca el producte i comprova si hi ha stock
    Product *stock_product;
    int found = 0;
    for (int i = 0; i < odysseus->product_count && !found; i++) {
        aux = UTILS_dupToUpperCase(odysseus->products[i].name);
        UTILS_toUpperCase(product_name);
        if (strcmp(product_name, aux) == 0) {
            found = 1;
            stock_product = &(odysseus->products[i]);
            if (sell_amount > stock_product->amount) {
                asprintf(&buffer, "You only have %d kg of %s.\n", stock_product->amount, stock_product->name);
                print(buffer);
                free(buffer);
                free(aux);
                return;
            }
        }
        free(aux);
    }
    if (!found) {
        asprintf(&buffer, "You don't have any %s\n", product_name);
        print(buffer);
        free(buffer);
        return;
    }
    // Producte trobat i suficient stock :)

    asprintf(&buffer, "%s&%d", stock_product->name, sell_amount);
    int bytes = COMM_sendMessage(socket_fd, COMM_SELL, 0x00, buffer);
    free(buffer);
    if (bytes == -1) {
        print("ERROR\n");
        close(socket_fd);
        location = LOCATION_UNKNOWN;
        return;
    }

    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("ERROR\n");
        close(socket_fd);
        location = LOCATION_UNKNOWN;
        return;
    }
    if (msg.type != COMM_SELL) {
        asprintf(&buffer, MSG_TYPE_ERR, msg.type);
        print(buffer);
        free(buffer);
        return;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return;
    }

    int split_count;
    char **splits = UTILS_splitString(msg.data, &split_count, '&');// OK&<product>&<amount>&<income>
    
    int income = atoi(splits[3]);

    //UTILS_toUpperCase(splits[1]);
    //aux = UTILS_dupToUpperCase(stock_product->name);  // per fer el match dels noms 100% case-insensitive

    if (strcmp(stock_product->name, splits[1]) == 0 && sell_amount == atoi(splits[2])) {
        stock_product->amount -= sell_amount;
        odysseus->gold += income;

        asprintf(&buffer, MSG_SOLD_PRODUCT, sell_amount, stock_product->name, income);
        print(buffer);
        free(buffer);
    } else print("[debug] caca no match\n");
    UTILS_freeStrings(splits, split_count);
    return;
}

void buyMap(int socket, int map_amount, char *island_name, NAV_Map *map, STOCK_OdysseusStock *stock) {
    COMM_Message msg;
    char *buf;

    asprintf(&buf, "%d", map_amount);
    COMM_sendMessage(socket, COMM_BUY_MAP, 0x00, buf);   // TODO controlar errors socket
    free(buf);

    int index = -1, total = 0;

    do {
        if (COMM_recieveMsg(socket, &msg) <= 0) {
            print("Communication error.\n");
            close(socket);
            location = LOCATION_UNKNOWN;
            return;
        }

        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
            print(buf);
            free(buf);
            print("Some routes may be skipped.\n");
            break;
        }

        int split_count;
        char **splits = UTILS_splitString(msg.data, &split_count, '&');
        // OK&50&<index>&<total>&<name>&<ip>&<port>

        print(msg.data);
        print("\n");// DEBUG

        index = atoi(splits[2]);    // si ha rebut OK&50&0
        if (index == 0) {
            UTILS_freeStrings(splits, split_count);
            print(MSG_FULL_MAP);
            break;
        }
        total = atoi(splits[3]);
        char *name = splits[4];
        char *ip = splits[5];
        int port = atoi(splits[6]);

        if (!NAV_isRegistered(map, name)) {
            NAV_addIsland(map, name, ip, port);
        }
        NAV_addRoute(map, island_name, name);

        UTILS_freeStrings(splits, split_count);
    } while (index < total);

    if (index >= 0) {
        STOCK_spendGold()
        asprintf(&buf, MSG_BOUGHT_MAP, island_name, 50);
        print(buf);
        free(buf);
    } else {
        print("ERROR: Couldn't buy MAP due to communication errors.\n");
    }
}

int deliverAndGetSignedObject(int socket, Voyage voyage) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, MSG_DELIVERING_OBJ, voyage.object, voyage.destination);
    print(buf);
    free(buf);

    asprintf(&buf, "%d&%s", voyage.id, voyage.object);
    COMM_sendMessage(socket, COMM_DELIVER, 0x00, buf);
    free(buf);

    if (!TRANSFER_send(socket, odysseus.files_path, voyage.obj_filename, TRANS_TAG_DELIVERY, 0x00)) {
        print("Object wasn't transferred correctly :/\n");
        return 0;
    }

    asprintf(&buf, MSG_STAMPING_OBJ, voyage.destination);
    print(buf);
    free(buf);

    buf = TRANSFER_recv(socket, odysseus.files_path, TRANS_TAG_SIGNED);
    if (buf == NULL) {
        print("Error recieving the stamped object :(\n");
        return 0;
    }
    print(MSG_STAMP_RECIEVED);
    free(voyage.obj_filename);
    voyage.obj_filename = buf;
    buf = NULL;

    if (COMM_recieveMsg(socket, &msg) <= 0) {
        print("Communication error\n");
        return 0;
    }
    if (msg.type != COMM_DELIVER) {
        asprintf(&buf, MSG_TYPE_ERR, msg.type);
        print(buf);
        free(buf);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buf);
        free(buf);
        return 0;
    }

    asprintf(&buf, MSG_MARK_OBTAINED, voyage.destination);
    print(buf);
    free(buf);

    return 1;
}

int claimVoyageReward(int socket, Voyage voyage) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, MSG_PRESENTING_OBJ, voyage.object);
    print(buf);
    free(buf);

    asprintf(&buf, "%d", voyage.id);
    COMM_sendMessage(socket, COMM_CLAIM, 0x00, buf);
    free(buf);

    if (!TRANSFER_send(socket, odysseus.files_path, voyage.obj_filename, TRANS_TAG_CLAIM, 0x00)) {
        print("CLAIM: Transfer error!\n");
        return 0;
    }
    print("Object transferred correctly.\n");

    if (COMM_recieveMsg(socket, &msg) <= 0) {
        print("Communication error\n");
        return 0;
    }
    if (msg.type != COMM_CLAIM) {
        asprintf(&buf, MSG_TYPE_ERR, msg.type);
        print(buf);
        free(buf);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buf);
        free(buf);
        return 0;
    }

    int n_splits;
    char **splits = UTILS_splitString(msg.data, &n_splits, '&');
    if (n_splits == 2 && !strcmp(splits[0], "OK")) {
        asprintf(&buf, MSG_GLYPH_VERIFIED, voyage.destination);
        print(buf);
        free(buf);
    } else {
        asprintf(&buf, "Glyph of %s NOT verified :(\n", voyage.destination);
        print(buf);
        free(buf);
        UTILS_freeStrings(splits, n_splits);
        return 0;
    }

    int reward = atoi(splits[1]);
    asprintf(&buf, MSG_REWARDED, reward);
    print(buf);
    free(buf);

    odysseus.gold += reward;   // Guanya la Reward :)
    return 1;
}

void showStatus(OdysseusConfig *config, STOCK_OdysseusStock *stock, VoyageData *v_data, char *location_name) {
    char *buf = UTILS_dupToUpperCase(config->name);

    // Mostra el NOM
    print("--- ");
    print(buf);
    print(" ---\n");
    free(buf);

    // Mostra GOLD + llistat PRODUCTES (stock)
    STOCK_showProvisions(stock);

    // Mostra info MISSIÓ actual
    print("\nCurrent voyage: ");
    if (!v_data->is_set) print("None\n");
    else {
        asprintf(&buf, "%s -> %s\nReward: %d\nObject: %s\n", 
            v_data->voyage.object,
            v_data->voyage.destination,
            v_data->voyage.reward,
            v_data->obj_filename
        );
        print(buf);
        free(buf);
    }

    asprintf(&buf, "Current location: %s\n", location_name);
    print(buf);
    free(buf);
}

/**
 * main
 */
int main(int argc, char **argv) {
    if (argc != 2) {
        print(MSG_USAGE);
        return 1;
    }
    char *buffer;
    char *aux;

    char *config_file = argv[1];

    signal(SIGINT, handleSIGINT);
    signal(SIGALRM, handleSIGALRM);

    int fd = open(config_file, O_RDONLY);
    if (fd < 0) {
        asprintf(&buffer, "Cannot open configuration file '%s'\n", config_file);
        print(buffer);
        free(buffer);
        return -1;
    }

    // Carrega la config
    OdysseusConfig odysseus_config
    if (loadConfig(fd, &odysseus_config) == 0) {
        freeConfig(&odysseus_config);
        close(fd);
        return -1;
    }
    close(fd);

    // Carrega l'stock persistent
    print("Loading persistent status...\n");

    if (!STOCK_loadPersistentStock(odysseus_config.files_path, &odysseus_stock)) {
        print("No persistent data. Loading from config file...\b");

        if (!STOCK_loadStockFromConfig(config_file, &odysseus_stock)) {
            print("Error loading Odysseus data.\n");
            return -1;
        }
    }
    
    VoyageData voyage_data;
    voyag_data.is_set = 0;

    char *island_name = NULL;

    MRKT_Market market = MRKT_newMarket();

    NAV_Map map = NAV_newMap();
    NAV_addIsland(&map, STR_AEAEA, odysseus_config.aeaea_ip, odysseus_config.aeaea_port);

    asprintf(&buffer, "Odysseus %s is ready to sail.\n", odysseus_config.name);
    print(buffer);
    free(buffer);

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

        switch (option) {
            case OPTN_CONNECT_ITHACA:
                if (location == LOCATION_ITHACA) {
                    print("Already connected to Ithaca\n");
                    break;
                }
                
                if (location == LOCATION_ISLAND) {
                    if (!exitIsland(island_socket, island_name)) {
                        asprintf(&buffer, "Unable to leave %s.\n", island_name);
                        print(buffer);
                        free(buffer);
                        break;
                    }
                    free(island_name);
                    location = LOCATION_UNKNOWN;
                    print("Returning directly to Ithaca...\n");
                }

                // connexio socket
                island_socket = COMM_clientConnectSocket(odysseus_config.ithaca_ip, odysseus_config.ithaca_port);
                if (island_socket == -1) {
                    asprintf(&buffer, "Can't connect to Ithaca on %s:%d\n", odysseus_config.ithaca_ip, odysseus_config.ithaca_port);
                    print(buffer);
                    free(buffer);
                    break;
                }

                // Connexio protocol
                if (!connectIthaca(island_socket, odysseus_config.name)) {
                    close(island_socket);
                    break;
                }
                island_name = strdup(STR_ITHACA);
                location = LOCATION_ITHACA;
                print("Connected to Ithaca.\n");
                break;

            case OPTN_LIST_VOYAGES:
                if (location != LOCATION_ITHACA) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }

                COMM_sendMessage(island_socket, COMM_LIST_VOYAGES, 0x00, "");
                //todo: comprovar errors (si treiem la comprovació de dalt)

                // va fent read()s dels voyages de ithaca
                Voyage *voyages = NULL;
                int num_voyages = getListVoyagesResponse(island_socket, &voyages);
                
                // mostra voyages per pantalla
                printVoyagesList(voyages, num_voyages);

                for (int i = 0; i < num_voyages; i++) freeVoyage(voyages[i]);
                free(voyages);
                voyages = NULL;
                break;

            case OPTN_ACCEPT:
                if (location != LOCATION_ITHACA || voyage_set) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                int voyage_id = atoi(cmd_args[1]);

                // Accepta la missió
                acceptVoyage(island_socket, voyage_id, &voyage);
                if (voyage.is_set) {
                    asprintf(&buffer, "Voyage %d accepted.\nDestination: %s.\n", current_voyage.id, current_voyage.destination);
                    print(buffer);
                    free(buffer);
                }

                break;

            case OPTN_SAIL:
                if (location == LOCATION_UNKNOWN || !voyage_set) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                
                char *dest_name = cmd_args[1];
                // AEAEA --> Aeaea
                UTILS_toLowerCase(dest_name);
                dest_name[0] = dest_name[0] - ('a' - 'A');

                if (!strcmp(island_name, dest_name)) {
                    print("You are already here!\n");
                    break;
                }

                // Comprova si és adjacent la illa
                if (!canSailTo(island_name, dest_name, &map)) {
                    asprintf(&buffer, MSG_CANT_SAIL, dest_name);
                    print(buffer);
                    free(buffer);
                    break;
                }

                // Marxa de la illa
                if (!exitIsland(island_socket, island_name)) break;
                // Es connecta a la nova
                island_socket = performSail(dest_name, &map);
                if (island_socket == -1) break; // TODO forceDisconnect() ?

                // ha exited OK
                free(island_name);
                island_name = strdup(dest_name);
                MRKT_resetMarket(&market);
                location = LOCATION_ISLAND;
                break;  // END OPTN_SAIL

            case OPTN_MAP:
                NAV_printMap(&map);
                break;

            case OPTN_LIST_MARKET:
                if (location != LOCATION_ISLAND) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }

                if (!MRKT_isEmpty(&market)) MRKT_resetMarket(&market);
                if (performListMarket(island_socket, island_name, &market) == -1) {
                    print("ERROR: Island disconnected\n");
                    close(island_socket);
                    location = LOCATION_UNKNOWN;
                }
                break;

            case OPTN_BUY:
                if (location != LOCATION_ISLAND) {
                    print("You are not on an island.\n");
                    break;
                }

                if (MRKT_isEmpty(&market)) {
                    print("You must first list this island's market.\n\texecute: 'LIST MARKET'\n");
                    break;
                }

                // TODO refactor
                performBuyProduct(island_socket, cmd_args[1], atoi(cmd_args[2]), &odysseus_config, &market);
                break;

            case OPTN_BUY_MAP:
                if (location != LOCATION_ISLAND) {
                    print("You are not on an island.\n");
                    break;
                }
                int map_amount = atoi(cmd_args[2]);
                if (map_amount != 1) {
                    print("MAP mount must be 1.\n");
                    break;
                }
                if (odysseus_stock.gold < 50) {
                    print("Not enough gold!\n");
                    break;
                }
                buyMap(island_socket, map_amount, island_name, &map);// TODO revisar resta diners
                break;

            case OPTN_SELL:
                if (location != LOCATION_ISLAND) {
                    print("You are not on an island.\n");
                    break;
                }

                // TODO refactor
                sellProduct(island_socket, cmd_args[1], atoi(cmd_args[2]), &odysseus);
                break;

            case OPTN_STATUS:
                showStatus(
                    &odysseus_config,
                    &odysseus_stock,
                    &voyage_data,
                    (location == LOCATION_UNKNOWN ? "Unknown" : island_name)
                );
                break;

            case OPTN_DELIVER:
                if (location != LOCATION_ISLAND) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                if (strcmp(voyage_data.voyage.destination, island_name) != 0) {
                    print("You haven't reached your destination yet!\n");
                    break;
                }
                deliverAndGetSignedObject(island_socket, current_voyage);   // TODO ojo Voyage/VoyageData
                break;

            case OPTN_CLAIM:
                if (location != LOCATION_ITHACA) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                claimVoyageReward(island_socket, current_voyage);   // TODO ojo Voyage/VoyageData
                break;
        }

        UTILS_freeStrings(cmd_args, arg_count);
        free(command);
    }

    if (island_name != NULL) free(island_name);
    if (voyage_data.is_set) freeVoyage(voyage_data.voyage);
    NAV_resetMap(&map);
    MRKT_resetMarket(&market);
    freeConfig(&odysseus_config);

    return 0;
}