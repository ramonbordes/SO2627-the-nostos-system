/**
 * Odysseus.c - Processos Odysseus
 */
// TODO fer g_island_socket = -1; despres dels close()
#define _GNU_SOURCE
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <strings.h>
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
#include "voyage.h"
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

OdysseusConfig odysseus_config;
STOCK_Stock odysseus_stock;

int g_running = 1;
int g_lost_at_sea = 0;
int g_island_socket = -1;  // socket illa
int g_location = LOCATION_UNKNOWN;

/**
 * Handler del signal Ctrl+C
 */
void handleSIGINT() {
    close(STDIN_FILENO);    // tanca FD 0 (stdin)
    print("\n");
    if (g_location != LOCATION_UNKNOWN) close(g_island_socket); // tanca FD socket Illa/Ithaca
    g_running = 0;
}

/**
 * Handler del SIGALRM
 */
void handleSIGALRM() {
    alarm(5);

    char *buffer;
    print(MSG_CONSUME_RATION);
    if (STOCK_consumeRation(&odysseus_stock) == STOCK_NO_PROVISIONS) {
        g_lost_at_sea = 1;

        print(MSG_EXHAUSTED_PROVISIONS);
        asprintf(&buffer, "Odysseus %s has been lost at sea.\n", odysseus_config.name);
        print(buffer);
        free(buffer);

        alarm(0);
        raise(SIGINT);// TODO aixo esta ben fet??
        return;
    }

    asprintf(&buffer, "Provisions remaining: %d kg\n", STOCK_getTotalProvisions(&odysseus_stock));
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
            free(aux);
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
 * Accepta una missió segons el protocol amb Ithaca
 * @param socket fd del socket a Ithaca
 * @param voyage_id ID del viatge a acceptar
 * @param voyage punter a struct VoyageData on es guardaran les dades de la missio
 * @param files_dir ruta del directori dels fitxers d'odysseus
 * @return 1 si OK, sino 0
 */
int acceptVoyage(int socket, int voyage_id, VOY_Voyage *voyage, char *files_dir) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, "%d", voyage_id);
    COMM_sendMessage(socket, COMM_ACCEPT, 0x00, buf);
    free(buf);

    if (COMM_recieveMsg(socket, &msg) <= 0) {
        print(MSG_SOCKET_ERROR);
        close(socket);
        g_location = LOCATION_UNKNOWN;
        return 0;
    }
    if (msg.type != COMM_ACCEPT) {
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

    // OK&<id>&<Object>&<Destination>&<Reward>
    int n_tokens;
    char **tokens = UTILS_splitString(msg.data, &n_tokens, '&');
    if (n_tokens != 5) {
        UTILS_freeStrings(tokens, n_tokens);
        return 0;
    }
    if (strcmp(tokens[0], "OK") != 0) {
        UTILS_freeStrings(tokens, n_tokens);
        return 0;
    }
    int id = atoi(tokens[1]);
    char *object = strdup(tokens[2]);
    char *destination = strdup(tokens[3]);
    int reward = atoi(tokens[4]);

    UTILS_freeStrings(tokens, n_tokens);

    char *obj_filename = TRANSFER_recv(socket, files_dir, TRANS_TAG_OBJECT);
    if (obj_filename == NULL) {
        print("Error accepting Object for the voyage!\n");
        free(object);
        free(destination);
        return 0;
    }
    VOY_activateVoyage(id, object, destination, reward, obj_filename, voyage);

    return 1;
}

/**
 * Demana a Ithaca els viatges disponibles i els llista per pantalla
 * @param socket_fd FD del socket connectat a Ithaca
 * @return 1 si s'han rebut tots els voyages, 0 altrament
 */
int listVoyages(int socket_fd) {
    char *buf;

    int index = -1;
    int total = 0;

    if (COMM_sendMessage(socket_fd, COMM_LIST_VOYAGES, 0x00, "") <= 0) {
        print(MSG_SOCKET_ERROR);
        close(socket_fd);
        g_location = LOCATION_UNKNOWN;
        return 0;
    }

    print("--- AVAILABLE VOYAGES ---\n");
    do {
        COMM_Message msg;
        int bytes_read = COMM_recieveMsg(socket_fd, &msg);
        if (bytes_read <= 0) {
            // TODO
            print("cacaaaaa\n");
            break;
        }
        if (msg.type != COMM_LIST_VOYAGES) {
            asprintf(&buf, MSG_TYPE_ERR, msg.type);
            print(buf);
            free(buf);
            break;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
            print(buf);
            free(buf);
            break;
        }

        //asprintf(&buf, "[debug] trama: <%s>\n", msg.data); print(buf); free(buf);//debug

        // parseja resposta
        int num_splits;
        char **split_data = UTILS_splitString(msg.data, &num_splits, '&');
        if (num_splits != 6) {
            print("[debug] Response format error\n");
            UTILS_freeStrings(split_data, num_splits);
            break;
        }

        index = atoi(split_data[0]);
        total = atoi(split_data[1]);

        //asprintf(&buf, "[debug] index[%d] total[%d]\n", index, total); print(buf); free(buf);//debug

        int id = atoi(split_data[2]);
        char *object = split_data[3];
        char *destination = split_data[4];
        int reward = atoi(split_data[5]);

        // Mostra el Voyage
        asprintf(&buf, "%2d. %-20s -> %-12s [%4d]\n", id, object, destination, reward);
        print(buf);
        free(buf);
        
        UTILS_freeStrings(split_data, num_splits);
    } while (index < total);

    return (index == total);
}

/**
 * Comprova si Odysseus pot navegar entre 2 illes (Ithaca inclosa en la lògica)
 * @return 1 si es pot navegar des de la illa `src_name` a `dest_name`
 */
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

/**
 * @param isl_socket punter a g_island_socket (o var. q es faci servir pel FD del socket d la Illa)
 * @return 1 si OK, 0 si error
 */
int connectToIsland(int *isl_socket, char *odysseus_name, char *dest_name, NAV_Map *map) {
    char *buf;

    asprintf(&buf, MSG_SAILING_TO, dest_name);
    print(buf);
    free(buf);

    char *ip = NAV_getIP(map, dest_name);
    int port = NAV_getPort(map, dest_name);

    *isl_socket = COMM_clientConnectSocket(ip, port);
    if (*isl_socket == -1) {
        asprintf(&buf, "Can't connect to %s on %s:%d\n", dest_name, ip, port);
        print(buf);
        free(buf);
        return 0;
    }

    asprintf(&buf, MSG_CONNECTED_TO, dest_name);
    print(buf);
    free(buf);

    if (!connectAndWaitIsland(*isl_socket, odysseus_name)) {
        close(*isl_socket);
        *isl_socket = -1;
        g_location = LOCATION_UNKNOWN;
        return 0;
    }

    asprintf(&buf, MSG_ACCESS_GRANTED, dest_name);
    print(buf);
    free(buf);

    return 1;
}

/**
 * Demana i llista per pantalla els productes disponibles del mercat d'una illa.
 * @param socket_fd FD del socket connectat a la illa
 * @param island_name nom de la illa
 * @param market punter a struct MRKT_Market on s'emmagatzemaran les dades dels productes i preus de la illa
 * @param show si aquest flag val 0, NO es mostrarà l'output de la comanda per pantalla (només es guarda el market)
 */
int listMarket(int socket_fd, char *island_name, MRKT_Market *market, int show) {
    if (!MRKT_isEmpty(market)) MRKT_resetMarket(market);
    
    COMM_sendMessage(socket_fd, COMM_LIST_MARKET, 0x00, "");// TODO errors?

    char *buffer;
    if (show) {
        buffer = UTILS_dupToUpperCase(island_name); //--- <ISLAND> MARKET ---\n
        print("--- ");
        print(buffer);
        print(" MARKET ---\n");
        free(buffer);
    } 

    COMM_Message msg;
    int index = -1;
    int total = 0;

    do {
        int bytes = COMM_recieveMsg(socket_fd, &msg);
        if (bytes <= 0) {
            if (show) print("ERROR: Communication error. Truncating market list.\n");// TODO
            return -1;
        }
        if (msg.type != COMM_LIST_MARKET) {
            asprintf(&buffer, MSG_TYPE_ERR, msg.type);
            if (show) print(buffer);
            free(buffer);
            return 0;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
            if (show) print(buffer);
            free(buffer);
            return 0;
        }

        int num_splits;
        char **split_data = UTILS_splitString(msg.data, &num_splits, '&');
        if (num_splits != 5) {
            if (show) print("ERROR: Response format error. Skipping entry.\n");
            UTILS_freeStrings(split_data, num_splits);
            continue;
        }

        index = atoi(split_data[0]);
        total = atoi(split_data[1]);

        char *name = split_data[2];
        int amount = atoi(split_data[3]);
        int price = atoi(split_data[4]);

        // mostra item de la llista
        if (strcmp(name, STR_MAP) != 0) asprintf(&buffer, "%-32s%4d kg %4d gold/kg\n", name, amount, price);
        else asprintf(&buffer, "%-32s        %4d gold\n", name, price); // MAPA
        if (show) print(buffer);
        free(buffer);

        MRKT_addProduct(market, name, price);

        UTILS_freeStrings(split_data, num_splits);
    } while (index < total);

    return 1;
}

void buyProduct(int socket_fd, char *product, int amount, STOCK_Stock *stock, MRKT_Market *market) {
    char *buffer;
    int bytes;

    int price = MRKT_getProductPrice(market, product);
    if (price == -1) {
        asprintf(&buffer, "No %s available in this market.\n", product);
        print(buffer);
        free(buffer);
        return;
    }
    if (STOCK_canBuy(stock, amount, price) != STOCK_OK) {
        asprintf(&buffer, "Cannot buy %s x%d (%d gold). Not enough gold!\n", product, amount, price * amount);
        print(buffer);
        free(buffer);
        return;
    }

    // CAL MRKT_getRealName ?? la cerca a Island hauria de ser case-insensitive tmb :/
    asprintf(&buffer, "%s&%d", MRKT_getRealName(market, product), amount);   // <product>&<amount>
    bytes = COMM_sendMessage(socket_fd, COMM_BUY, 0x00, buffer);
    free(buffer);
    if (bytes == -1) {
        print(MSG_SOCKET_ERROR);
        close(socket_fd);
        g_location = LOCATION_UNKNOWN;
        return;
    }

    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print(MSG_SOCKET_ERROR);
        close(socket_fd);
        g_location = LOCATION_UNKNOWN;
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
    if (split_count != 4 || (split_count == 4 && strcmp(splits[0], "OK") != 0)) {
        print("Protocol error :(\n");
        UTILS_freeStrings(splits, split_count);
        return;
    }
    
    char *final_product = splits[1];
    int final_amount = atoi(splits[2]);
    int final_cost = atoi(splits[3]);

    STOCK_buyProduct(stock, final_product, final_amount, final_cost);
    
    asprintf(&buffer, MSG_BOUGHT_PRODUCT, final_amount, final_product, final_cost);
    print(buffer);
    free(buffer);

    UTILS_freeStrings(splits, split_count);
    return;
}

void sellProduct(int socket_fd, char *product_name, int sell_amount, STOCK_Stock *stock) {
    char *buf;

    // Comprova si hi ha stock suficient i exsteix el producte
    int ret = STOCK_canSell(stock, product_name, sell_amount);
    if (ret != STOCK_OK) {
        if (ret == STOCK_NO_AMOUNT) asprintf(&buf, "Can't sell. Not enough %s left.\n", product_name);
        else if (ret == STOCK_NO_PRODUCT) asprintf(&buf, "Can't sell. No %s in the cellar.\n", product_name);
        print(buf);
        free(buf);
        return;
    }
    // Producte trobat i suficient stock :)

    char *real_product_name = STOCK_getRealName(stock, product_name);
    asprintf(&buf, "%s&%d", real_product_name, sell_amount);
    int bytes = COMM_sendMessage(socket_fd, COMM_SELL, 0x00, buf);
    free(buf);
    if (bytes == -1) {
        print(MSG_SOCKET_ERROR);
        close(socket_fd);
        g_location = LOCATION_UNKNOWN;
        return;
    }

    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print(MSG_SOCKET_ERROR);
        close(socket_fd);
        g_location = LOCATION_UNKNOWN;
        return;
    }
    if (msg.type != COMM_SELL) {
        asprintf(&buf, MSG_TYPE_ERR, msg.type);
        print(buf);
        free(buf);
        return;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buf);
        free(buf);
        return;
    }

    int split_count;
    char **splits = UTILS_splitString(msg.data, &split_count, '&');// OK&<product>&<amount>&<income>
    
    char *final_product = splits[1];
    int final_amount = atoi(splits[2]);
    int income = atoi(splits[3]);

    STOCK_sellProduct(stock, final_product, final_amount, income);
    // TODO save status?

    asprintf(&buf, MSG_SOLD_PRODUCT, final_amount, final_product, income);
    print(buf);
    free(buf);

    UTILS_freeStrings(splits, split_count);
    return;
}

/**
 * Fa el protocol de BUY MAP per comprar mapa de les illes adjacents
 * @return 1 si OK, sino 0
 */
int buyMap(int socket, int map_amount, char *island_name, NAV_Map *map) {
    COMM_Message msg;
    char *buf;

    asprintf(&buf, "%d", map_amount);
    COMM_sendMessage(socket, COMM_BUY_MAP, 0x00, buf);   // TODO controlar errors socket
    free(buf);

    int index = -1, total = 0;

    do {
        if (COMM_recieveMsg(socket, &msg) <= 0) {
            print(MSG_SOCKET_ERROR);
            close(socket);
            g_location = LOCATION_UNKNOWN;
            return 0;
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

    if (index > 0) {
        asprintf(&buf, MSG_BOUGHT_MAP, island_name, 50);
        print(buf);
        free(buf);
        return 1;
    } else {
        return 0;
    }
}

// TODO: fer retornar char * al nou filename / NULL si error ?? --> es fa VOY_deliverVoyage al main() + llegible
int deliverAndGetSignedObject(int socket, char *files_dir, VOY_Voyage *voyage) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, MSG_DELIVERING_OBJ, voyage->object_name, voyage->destination);
    print(buf);
    free(buf);

    asprintf(&buf, "%d&%s", voyage->id, voyage->object_name);
    COMM_sendMessage(socket, COMM_DELIVER, 0x00, buf);
    free(buf);

    if (!TRANSFER_send(socket, files_dir, voyage->obj_filename, TRANS_TAG_DELIVERY, 0x00)) {
        print("Object wasn't transferred correctly :/\n");
        return 0;
    }

    asprintf(&buf, MSG_STAMPING_OBJ, voyage->destination);
    print(buf);
    free(buf);

    char *aux_filename = TRANSFER_recv(socket, files_dir, TRANS_TAG_SIGNED);
    if (aux_filename == NULL) {
        print("Error recieving the stamped object :(\n");
        return 0;
    }
    print(MSG_STAMP_RECIEVED);

    if (COMM_recieveMsg(socket, &msg) <= 0) {
        print("Communication error\n");
        close(socket);
        g_location = LOCATION_UNKNOWN;
        free(aux_filename);
        return 0;
    }
    if (msg.type != COMM_DELIVER) {
        asprintf(&buf, MSG_TYPE_ERR, msg.type);
        print(buf);
        free(buf);
        free(aux_filename);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buf);
        free(buf);
        free(aux_filename);
        return 0;
    }

    asprintf(&buf, MSG_MARK_OBTAINED, voyage->destination);
    print(buf);
    free(buf);

    // posa voyage.status = VOYAGE_DELIVERED :)
    VOY_deliverVoyage(aux_filename, voyage);
    free(aux_filename);

    return 1;
}

/**
 * Fa el protocoll de CLAIM d'un Voyage
 * @param socket FD del socket d la Illa
 * @param files_dir path de la carpeta on aquest Odysseus gurardarà els fitxers
 * @param voyage Voyage actiu
 * @return Recompensa del voyage (# enter positiu) en gold, 0 si error
 */
int claimVoyageReward(int socket, char *files_dir, VOY_Voyage voyage) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, MSG_PRESENTING_OBJ, voyage.object_name);
    print(buf);
    free(buf);

    asprintf(&buf, "%d", voyage.id);
    COMM_sendMessage(socket, COMM_CLAIM, 0x00, buf);
    free(buf);

    if (!TRANSFER_send(socket, files_dir, voyage.obj_filename, TRANS_TAG_CLAIM, 0x00)) {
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

    asprintf(&buf, MSG_VOYAGE_COMPLETED, voyage.id);
    print(buf);
    free(buf);

    int reward = atoi(splits[1]);
    asprintf(&buf, MSG_REWARDED, reward);
    print(buf);
    free(buf);

    UTILS_freeStrings(splits, n_splits);

    return reward;
}

void showStatus(OdysseusConfig *config, STOCK_Stock *stock, VOY_Voyage *voyage, char *location_name) {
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
    if (voyage->status == VOYAGE_NONE) print("None\n");
    else {
        asprintf(&buf, "%s -> %s\nReward: %d\nObject: %s\n", 
            voyage->object_name,
            voyage->destination,
            voyage->reward,
            voyage->obj_filename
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
    //OdysseusConfig odysseus_config --> global
    if (loadConfig(fd, &odysseus_config) == 0) {
        freeConfig(&odysseus_config);
        close(fd);
        return -1;
    }
    close(fd);

    // Carrega l'stock persistent
    print("Loading persistent status...\n");

    if (!STOCK_loadPersistentStock(odysseus_config.files_path, &odysseus_stock)) {
        print("No persistent data. Loading from config file...\n");

        if (!STOCK_loadStockFromConfig(config_file, &odysseus_stock)) {
            print("Error loading Odysseus data.\n");
            return -1;
        }
    }

    char *island_name = NULL;
    VOY_Voyage voyage = VOY_initVoyage();
    MRKT_Market market = MRKT_newMarket();
    NAV_Map map = NAV_newMap();
    NAV_addIsland(&map, STR_AEAEA, odysseus_config.aeaea_ip, odysseus_config.aeaea_port);

    asprintf(&buffer, "Odysseus %s is ready to sail.\n", odysseus_config.name);
    print(buffer);
    free(buffer);

    while (g_running) {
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
                if (g_location == LOCATION_ITHACA) {
                    print("Already connected to Ithaca\n");
                    break;
                }
                
                if (g_location == LOCATION_ISLAND) {
                    if (!exitIsland(g_island_socket, island_name)) {
                        asprintf(&buffer, "Unable to leave %s.\n", island_name);
                        print(buffer);
                        free(buffer);
                        break;
                    }
                    free(island_name);
                    island_name = NULL;
                    g_location = LOCATION_UNKNOWN;
                    print("Returning directly to Ithaca...\n");
                }

                // connexio socket
                g_island_socket = COMM_clientConnectSocket(odysseus_config.ithaca_ip, odysseus_config.ithaca_port);
                if (g_island_socket == -1) {
                    asprintf(&buffer, "Can't connect to Ithaca on %s:%d\n", odysseus_config.ithaca_ip, odysseus_config.ithaca_port);
                    print(buffer);
                    free(buffer);
                    break;
                }

                // Connexio protocol
                if (!connectIthaca(g_island_socket, odysseus_config.name)) {
                    close(g_island_socket);
                    break;
                }
                island_name = strdup(STR_ITHACA);
                g_location = LOCATION_ITHACA;
                print("Connected to Ithaca.\n");
                break;

            case OPTN_LIST_VOYAGES:
                if (g_location != LOCATION_ITHACA || voyage.status != VOYAGE_NONE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                listVoyages(g_island_socket);
                break;

            case OPTN_ACCEPT:
                if (g_location != LOCATION_ITHACA || voyage.status != VOYAGE_NONE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                int voyage_id = atoi(cmd_args[1]);

                // Accepta la missió
                acceptVoyage(g_island_socket, voyage_id, &voyage, odysseus_config.files_path);
                if (voyage.status == VOYAGE_ACTIVE) {
                    asprintf(&buffer, "Voyage %d accepted.\nDestination: %s.\n", voyage.id, voyage.destination);
                    print(buffer);
                    free(buffer);
                }
                break;

            case OPTN_SAIL:
                if (g_location == LOCATION_UNKNOWN) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                char *dest_name = cmd_args[1];
                // AEAEA --> Aeaea
                UTILS_toLowerCase(dest_name);
                dest_name[0] = dest_name[0] - ('a' - 'A');

                if (!strcmp(island_name, dest_name)) {
                    asprintf(&buffer, "Already on %s.\n", island_name);
                    print(buffer);
                    free(buffer);
                    break;
                }

                // Comprova si és adjacent la illa
                if (!canSailTo(island_name, dest_name, &map)) {
                    asprintf(&buffer, MSG_CANT_SAIL, dest_name);
                    print(buffer);
                    free(buffer);
                    break;
                }
                
                if (!exitIsland(g_island_socket, island_name)) {
                    asprintf(&buffer, "Unable to leave %s.\n", island_name);
                    print(buffer);
                    free(buffer);
                    break;
                }
                g_island_socket = -1;
                g_location = LOCATION_UNKNOWN;
            
                // Es connecta a la nova
                if (!connectToIsland(&g_island_socket, odysseus_config.name, dest_name, &map)) break; // TODO forceDisconnect() ?

                free(island_name);
                island_name = strdup(dest_name);
                MRKT_resetMarket(&market);
                g_location = LOCATION_ISLAND;
                break;

            case OPTN_MAP:
                NAV_printMap(&map);
                break;

            case OPTN_LIST_MARKET:
                if (g_location != LOCATION_ISLAND) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                //if (!MRKT_isEmpty(&market)) MRKT_resetMarket(&market); // (ja ho fa a dintre de la funcio)
                if (listMarket(g_island_socket, island_name, &market, 1) == -1) {
                    print(MSG_SOCKET_ERROR);
                    close(g_island_socket);
                    g_location = LOCATION_UNKNOWN;
                }
                break;

            case OPTN_BUY:
                if (g_location != LOCATION_ISLAND) {
                    print("You are not on an island.\n");
                    break;
                }

                if (MRKT_isEmpty(&market)) {
                    // fer list market d'strangis
                    if (listMarket(g_island_socket, island_name, &market, 0) <= 0) {
                        print(MSG_SOCKET_ERROR);
                        close(g_island_socket);
                        g_location = LOCATION_UNKNOWN;
                        break;
                    }
                }
                buyProduct(g_island_socket, cmd_args[1], atoi(cmd_args[2]), &odysseus_stock, &market);
                STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                break;

            case OPTN_BUY_MAP:
                if (g_location != LOCATION_ISLAND) {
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
                if (buyMap(g_island_socket, map_amount, island_name, &map)) {
                    STOCK_spendGold(&odysseus_stock, 50);
                    STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                }
                break;

            case OPTN_SELL:
                if (g_location != LOCATION_ISLAND) {
                    print("You are not on an island.\n");
                    break;
                }
                // TODO refactor
                sellProduct(g_island_socket, cmd_args[1], atoi(cmd_args[2]), &odysseus_stock);
                STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                break;

            case OPTN_STATUS:
                showStatus(
                    &odysseus_config,
                    &odysseus_stock,
                    &voyage,
                    (g_location == LOCATION_UNKNOWN ? "Unknown" : island_name)
                );
                break;

            case OPTN_DELIVER:
                if (g_location != LOCATION_ISLAND || voyage.status != VOYAGE_ACTIVE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                if (strcmp(voyage.destination, island_name) != 0) {
                    print("You haven't reached your destination yet!\n");
                    break;
                }
                deliverAndGetSignedObject(g_island_socket, odysseus_config.files_path, &voyage);
                break;

            case OPTN_CLAIM:
                if (g_location != LOCATION_ITHACA) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                if (voyage.status != VOYAGE_DELIVERED) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                int reward = claimVoyageReward(g_island_socket, odysseus_config.files_path, voyage);
                if (reward > 0) {
                    STOCK_addGold(&odysseus_stock, reward);
                    STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                    // Reseteja el viatje per poder-ne fer un altre :)
                    VOY_freeVoyage(&voyage);
                    voyage = VOY_initVoyage();
                }
                break;
        }

        UTILS_freeStrings(cmd_args, arg_count);
        free(command);
    }
    // Arriba aqui després de Ctrl+C (SIGINT) / Timeout SIGALRM --> triggereja SIGINT

    if (g_lost_at_sea) STOCK_resetStock(odysseus_config.files_path);
    else STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);

    if (voyage.status != VOYAGE_NONE) VOY_freeVoyage(&voyage);

    if (island_name != NULL) free(island_name);

    NAV_resetMap(&map);
    MRKT_resetMarket(&market);
    STOCK_freeStock(&odysseus_stock);
    freeConfig(&odysseus_config);

    return 0;
}