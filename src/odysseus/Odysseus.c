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
#define MSG_TRUNC_ERROR "Protocol error. Skipping entries...\n"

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

#define LOCATION_NONE 0
#define LOCATION_ITHACA 1
#define LOCATION_ISLAND 2

#define SAIL_ERR -1
#define SAIL_WAIT 0
#define SAIL_DOCK 1

#define LIST_MRKT_SILENT 0
#define LIST_MRKT_VERBOSE 1

#define ERR_SOCKET -1
#define ERR_PROTOCOL 0
#define NO_ERR 1

typedef struct {
    char *files_path;    // Directori on es guarden els objectes rebuts i segellats.
    char *name;          // Nom de l'Odysseus.
    // IP i Port Ithaca
    char *ithaca_ip;     // Adreça IPv4 d'Ithaca.
    int ithaca_port;     // Port d'escolta d'Ithaca.
    // IP i Port Aeaea
    char *aeaea_ip;     // Adreça IPv4 d'Aeaea.
    int aeaea_port;     // Port d'escolta d'Aeaea.
} OdysseusConfig;

typedef struct {
    int fd;       // descriptor del socket
    char *name;  // nom del servidor connectat :)
} Connection;

OdysseusConfig odysseus_config;
STOCK_Stock odysseus_stock;

int g_running = 1;
int g_lost_at_sea = 0;

Connection g_island_conn;

/**
 * Inicialitza una connexió.
 * @return connexió inicialitzada
 */
Connection connInit() {
    Connection conn;
    conn.fd = -1;
    conn.name = NULL;
    return conn;
}
/**
 * Tanca una connexió.
 * @param conn punter a la connexió a tancar
 */
void connClose(Connection *conn) {
    if (conn->fd != -1) close(conn->fd);
    conn->fd = -1;
    if (conn->name != NULL) free(conn->name);
    conn->name = NULL;
}
/**
 * Obte la ubicació d'una connexió.
 * @param conn connexió de la qual es vol obtenir la ubicació
 * @return codi de la ubicació (LOCATION_NONE, LOCATION_ITHACA, LOCATION_ISLAND)
 */
int connGetLocation(Connection conn) {
    if (conn.fd == -1 || conn.name == NULL) return LOCATION_NONE;
    if (!strcmp(conn.name, STR_ITHACA)) return LOCATION_ITHACA;
    return LOCATION_ISLAND;
}



/**
 * Handler del signal Ctrl+C
 */
void handleSIGINT() {
    close(STDIN_FILENO);            // tanca FD 0 (stdin)
    print("\n");
    if (g_island_conn.fd != -1) {   // tanca FD socket Illa/Ithaca
        close(g_island_conn.fd);
        g_island_conn.fd = -1;
    }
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
    buffer = UTILS_readUntil(fd, '\n');
    if (buffer == NULL) return 0;
    config->files_path = UTILS_trimString(buffer);
    free(buffer);
    if (config->files_path == NULL) return 0;

    // Nom
    config->name = UTILS_readUntil(fd, ' ');
    if (config->name == NULL) return 0;

    // IP i PORT Ithaca
    config->ithaca_ip = UTILS_readUntil(fd, ' ');
    if (config->ithaca_ip == NULL) return 0;
    
    buffer = UTILS_readUntil(fd, '\n');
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
    config->aeaea_ip = UTILS_readUntil(fd, ' ');
    if (config->aeaea_ip == NULL) return 0;
    
    buffer = UTILS_readUntil(fd, '\n');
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
 * @param conn struct Connection
 * @param odysseus_name string amb el nom d'aquest proces Odysseus
 * @return `1` si s'ha connectat a Ithaca bé, Sino `0` si error i s'ha DESCONNECTAT.
 */
int handshakeIthaca(int socket_fd, char *odysseus_name) {
    char *buffer;

    if (COMM_sendMessage(socket_fd, COMM_CONNECT, 0x00, odysseus_name) <= 0) return 0;

    COMM_Message msg;
    if (COMM_recieveMsg(socket_fd, &msg) <= 0) return 0;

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
 * @return `SAIL_DOCK` si la illa contesta amb DOCK, `SAIL_WAIT` si la illa ens fa esperar (port ple), `SAIL_ERR`
 */
int handshakeIsland(int socket_fd, char *odysseus_name) {
    char *buffer;

    // Envia DOCK (PETICIÓ)
    if (COMM_sendMessage(socket_fd, COMM_DOCK, 0x00, odysseus_name) <= 0) return SAIL_ERR;
    // Espera DOCK (RESPOSTA)
    COMM_Message msg;
    if (COMM_recieveMsg(socket_fd, &msg) <= 0) return SAIL_ERR;
    if (msg.type != COMM_DOCK) {
        asprintf(&buffer, MSG_TYPE_ERR, msg.type);
        print(buffer);
        free(buffer);
        return SAIL_ERR;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return SAIL_ERR;
    }
    // Si es DOCKED retorna 1 :) (ja està connectat)
    if (!strcmp(msg.data, COMM_DATA_DOCKED)) return SAIL_DOCK;
    // Si es WAIT retorna 0
    if (!strcmp(msg.data, COMM_DATA_WAIT)) return SAIL_WAIT;
    // Sino caca
    return SAIL_ERR;
}

/**
 * Activa la espera passiva per q la illa obri el port
 * @param isl_socket FD del socket de la Island
 * @return 1 si reb el DOCK, 0 si Odysseus queda "lost at sea" o hi ha errors
 */
int waitIsland(int isl_socket) {
    alarm(5);   // Comença la espera

    // Es quedarà bloquejat esperant el DOCK
    COMM_Message msg;
    if (COMM_recieveMsg(isl_socket, &msg) <= 0) {
        alarm(0);
        return 0;
    }
    alarm(0);
    char *buf;
    if (msg.type != COMM_DOCK) {
        asprintf(&buf, MSG_TYPE_ERR, msg.type);
        print(buf);
        free(buf);
        alarm(0);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
        print(buf);
        free(buf);
        alarm(0);
        return 0;
    }

    if (!strcmp(msg.data, COMM_DATA_DOCKED)) {
        alarm(0);
        return 1;
    }

    return 0;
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
    // el socket es tanca al main amb connClose()
    return 1;
}

/**
 * Bla bla
 * @param dest_name nom de la Island a la q es vol navegar
 * @param ip IP de la Illa
 * @param port port on escolta la Illa
 * @param odysseus_name nom de l'Odysseus que s'hi vol connectar
 * @param conn punter a struct Connection (s'hi guarda el FD del socket + nom illa actual)
 * @return 1 si s'hi ha connectat, 0 si error o "lost at sea"
 */
int sailToIsland(char *dest_name, char *ip, int port, char *odysseus_name, Connection *conn) {
    char *buf;
    asprintf(&buf, MSG_SAILING_TO, dest_name);
    print(buf);
    free(buf);

    int socket_fd = COMM_clientConnectSocket(ip, port);
    if (socket_fd == -1) {
        asprintf(&buf, "Can't connect to %s on %s:%d\n", dest_name, ip, port);
        print(buf);
        free(buf);
        return 0;
    }
    // Socket connectat :)
    conn->fd = socket_fd;

    asprintf(&buf, MSG_CONNECTED_TO, dest_name);
    print(buf);
    free(buf);

    int ret = handshakeIsland(socket_fd, odysseus_name);
    if (ret == SAIL_ERR) return 0;

    if (ret == SAIL_WAIT) {
        print(MSG_HARBOR_FULL);
        if (!waitIsland(socket_fd)) return 0;
    }
    // ... SAIL_DOCK
    conn->name = strdup(dest_name);
    asprintf(&buf, MSG_ACCESS_GRANTED, dest_name);
    print(buf);
    free(buf);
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
int acceptVoyage(Connection *conn, int voyage_id, VOY_Voyage *voyage, char *files_dir) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, "%d", voyage_id);
    COMM_sendMessage(conn->fd, COMM_ACCEPT, 0x00, buf); // Envia ACCEPT REQUEST
    free(buf);

    if (COMM_recieveMsg(conn->fd, &msg) <= 0) { // Rep ACCEPT RESPONSE
        print(MSG_SOCKET_ERROR);
        connClose(conn);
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

    char *obj_filename = TRANSFER_recv(conn->fd, files_dir, TRANS_TAG_OBJECT);
    if (obj_filename == NULL) {
        print("Error accepting Object for the voyage!\n");
        free(object);
        free(destination);
        return 0;
    }

    VOY_activateVoyage(id, object, destination, reward, obj_filename, voyage);
    free(object);
    free(destination);
    free(obj_filename);
    return 1;
}

/**
 * Demana a Ithaca els viatges disponibles i els llista per pantalla
 * @param socket_fd FD del socket connectat a Ithaca
 * @return ERR_SOCKET si error amb el socket, ERR_PROTOCOL si error amb el protocol, NO_ERR si OK
 */
int listVoyages(int socket_fd) {
    char *buf;

    int index = -1;
    int total = 0;

    if (COMM_sendMessage(socket_fd, COMM_LIST_VOYAGES, 0x00, "") <= 0) return ERR_SOCKET;

    print("--- AVAILABLE VOYAGES ---\n");
    do {
        COMM_Message msg;
        if (COMM_recieveMsg(socket_fd, &msg) <= 0) return ERR_SOCKET;

        if (msg.type != COMM_LIST_VOYAGES) {
            asprintf(&buf, MSG_TYPE_ERR, msg.type);
            print(buf);
            free(buf);
            return ERR_PROTOCOL;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
            print(buf);
            free(buf);
            return ERR_PROTOCOL;
        }

        // parseja resposta
        int num_splits;
        char **split_data = UTILS_splitString(msg.data, &num_splits, '&');
        if (num_splits != 6) {
            UTILS_freeStrings(split_data, num_splits);
            return ERR_PROTOCOL;
        }

        index = atoi(split_data[0]);
        total = atoi(split_data[1]);

        int id = atoi(split_data[2]);
        char *object = split_data[3];
        char *destination = split_data[4];
        int reward = atoi(split_data[5]);

        // Mostra el Voyage
        asprintf(&buf, "%2d. %-24s -> %-12s [%4d]\n", id, object, destination, reward);
        print(buf);
        free(buf);
        
        UTILS_freeStrings(split_data, num_splits);
    } while (index < total);

    return NO_ERR;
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
 * Demana i llista per pantalla els productes disponibles del mercat d'una illa.
 * @param socket_fd FD del socket connectat a la illa
 * @param island_name nom de la illa
 * @param market punter a struct MRKT_Market on s'emmagatzemaran les dades dels productes i preus de la illa
 * @param show si aquest flag val 1, NO es mostrarà l'output de la comanda per pantalla (només es guarda el market)
 * @return `ERR_SOCKET` si error de comunicació. `ERR_PROTOCOL` si missatges invàlids, `NO_ERR` si tot OK.
 */
int listMarket(int socket_fd, char *island_name, MRKT_Market *market, int show) {
    if (!MRKT_isEmpty(market)) MRKT_resetMarket(market);
    
    if (COMM_sendMessage(socket_fd, COMM_LIST_MARKET, 0x00, "") <= 0) return ERR_SOCKET;

    char *buffer;
    if (show) {
        buffer = UTILS_dupToUpperCase(island_name); //--- <ISLAND> MARKET ---\n
        print("--- ");
        print(buffer);
        print(" MARKET ---\n");
        free(buffer);
    }

    int index = -1;
    int total = 0;

    do {
        COMM_Message msg;
        if (COMM_recieveMsg(socket_fd, &msg) <= 0) {
            if (show) print(MSG_TRUNC_ERROR);
            return ERR_SOCKET;
        }
        if (msg.type != COMM_LIST_MARKET) {
            asprintf(&buffer, MSG_TYPE_ERR, msg.type);
            if (show) print(buffer);
            free(buffer);
            return ERR_PROTOCOL;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buffer, MSG_RESPONSE_ERR, msg.data, msg.flags);
            if (show) print(buffer);
            free(buffer);
            return ERR_PROTOCOL;
        }

        int num_splits;
        char **split_data = UTILS_splitString(msg.data, &num_splits, '&');
        if (num_splits != 5) {
            if (show) print("[!] Response format error. Skipping entry.\n");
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

    return NO_ERR;
}

/**
 * Compra un producte.
 * @param conn connexió amb el servidor
 * @param product nom del producte a comprar
 * @param amount quantitat a comprar
 * @param stock punter al stock
 * @param market punter al mercat
 */
void buyProduct(Connection *conn, char *product, int amount, STOCK_Stock *stock, MRKT_Market *market) {
    char *buffer;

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
    int bytes = COMM_sendMessage(conn->fd, COMM_BUY, 0x00, buffer);
    free(buffer);
    if (bytes == -1) {
        print(MSG_SOCKET_ERROR);
        connClose(conn);
        return;
    }

    COMM_Message msg;
    if (COMM_recieveMsg(conn->fd, &msg) <= 0) {
        print(MSG_SOCKET_ERROR);
        connClose(conn);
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

/**
 * Fa el protocol de SELL per vendre un producte.
 * @param conn punter a la connexió amb l'illa
 * @param product_name nom del producte a vendre
 * @param sell_amount quantitat a vendre
 * @param stock punter al stock
 * @return 1 si OK, sino 0
 */
int sellProduct(Connection *conn, char *product_name, int sell_amount, STOCK_Stock *stock) {
    char *buf;

    // Comprova si hi ha stock suficient i exsteix el producte
    int ret = STOCK_canSell(stock, product_name, sell_amount);
    if (ret != STOCK_OK) {
        if (ret == STOCK_NO_AMOUNT) asprintf(&buf, "Can't sell. Not enough %s left.\n", product_name);
        else if (ret == STOCK_NO_PRODUCT) asprintf(&buf, "Can't sell. No %s in the cellar.\n", product_name);
        print(buf);
        free(buf);
        return 0;
    }
    // Producte trobat i suficient stock :)

    char *real_product_name = STOCK_getRealName(stock, product_name);
    asprintf(&buf, "%s&%d", real_product_name, sell_amount);
    int bytes = COMM_sendMessage(conn->fd, COMM_SELL, 0x00, buf);
    free(buf);
    if (bytes == -1) {
        print(MSG_SOCKET_ERROR);
        connClose(conn);
        return 0;
    }

    COMM_Message msg;
    bytes = COMM_recieveMsg(conn->fd, &msg);
    if (bytes <= 0) {
        print(MSG_SOCKET_ERROR);
        connClose(conn);
        return 0;
    }
    if (msg.type != COMM_SELL) {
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

    int split_count;
    char **splits = UTILS_splitString(msg.data, &split_count, '&');// OK&<product>&<amount>&<income>
    if (split_count != 4 || strcmp(splits[0], COMM_DATA_OK) != 0) {
        UTILS_freeStrings(splits, split_count);
        return 0;
    }
    char *final_product = splits[1];
    int final_amount = atoi(splits[2]);
    int income = atoi(splits[3]);

    STOCK_sellProduct(stock, final_product, final_amount, income);

    asprintf(&buf, MSG_SOLD_PRODUCT, final_amount, final_product, income);
    print(buf);
    free(buf);

    UTILS_freeStrings(splits, split_count);
    return 1;
}

/**
 * Fa el protocol de BUY MAP per comprar mapa de les illes adjacents
 * @param conn punter a la connexió amb l'illa
 * @param map_amount quantitat de mapes a comprar
 * @param map punter al mapa on afegir les illes
 * @return 1 si OK, sino 0
 */
int buyMap(Connection *conn, int map_amount, NAV_Map *map) {
    char *buf;
    asprintf(&buf, "%d", map_amount);
    if (COMM_sendMessage(conn->fd, COMM_BUY_MAP, 0x00, buf) <= 0) {
        free(buf);
        return 0;
    }
    free(buf);

    int cost;
    int index = -1, total = 0;
    do {
        COMM_Message msg;
        if (COMM_recieveMsg(conn->fd, &msg) <= 0) {
            print(MSG_SOCKET_ERROR);
            connClose(conn);
            return 0;
        }
        // TODO msg.type ??
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buf, MSG_RESPONSE_ERR, msg.data, msg.flags);
            print(buf);
            free(buf);
            print(MSG_TRUNC_ERROR);
            break;
        }

        int split_count;
        char **splits = UTILS_splitString(msg.data, &split_count, '&');
        if (split_count != 3 && split_count != 7) {
            UTILS_freeStrings(splits, split_count);
            print(MSG_TRUNC_ERROR);
            break;
        }

        // OK&50&<index>&<total>&<name>&<ip>&<port>
        print(msg.data);// debug
        print("\n");    //dbug

        if (strcmp(splits[0], "OK") != 0) {
            UTILS_freeStrings(splits, split_count);
            print(MSG_TRUNC_ERROR);
            break;
        }

        cost = atoi(splits[1]);

        index = atoi(splits[2]);    // si ha rebut OK&50&0
        if (index == 0) {
            UTILS_freeStrings(splits, split_count);
            print(MSG_FULL_MAP);
            break;
        }
        total = atoi(splits[3]);
        char *route_name = splits[4];
        char *ip = splits[5];
        int port = atoi(splits[6]);

        if (!NAV_isRegistered(map, route_name)) {
            NAV_addIsland(map, route_name, ip, port);
        }
        NAV_addRoute(map, conn->name, route_name);

        UTILS_freeStrings(splits, split_count);
    } while (index < total);

    if (index > 0) {
        asprintf(&buf, MSG_BOUGHT_MAP, conn->name, cost);
        print(buf);
        free(buf);
        return 1;
    } else {
        return 0;
    }
}

/* 
 * Fa el protocol de entrega i obtenció d'un objecte signat.
 * @param conn punter a la connexió amb l'illa
 * @param files_dir directori on es guarden els fitxers
 * @param voyage punter al voyage actiu
 * @return 1 si OK, sino 0
 */
// TODO: fer retornar char * al nou filename / NULL si error ?? --> es fa VOY_deliverVoyage al main() + llegible
int deliverAndGetSignedObject(Connection *conn, char *files_dir, VOY_Voyage *voyage) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, MSG_DELIVERING_OBJ, voyage->object_name, voyage->destination);
    print(buf);
    free(buf);

    asprintf(&buf, "%d&%s", voyage->id, voyage->object_name);
    COMM_sendMessage(conn->fd, COMM_DELIVER, 0x00, buf);
    free(buf);

    char *full_path;
    asprintf(&full_path, "%s/%s", files_dir, voyage->obj_filename);
    if (!TRANSFER_send(conn->fd, full_path, TRANS_TAG_DELIVERY, 0x00)) {
        free(full_path);
        print("Object wasn't transferred correctly :/\n");
        print(MSG_SOCKET_ERROR);// TODO cal?
        connClose(conn);
        return 0;
    }
    free(full_path);

    asprintf(&buf, MSG_STAMPING_OBJ, voyage->destination);
    print(buf);
    free(buf);

    char *aux_filename = TRANSFER_recv(conn->fd, files_dir, TRANS_TAG_SIGNED);
    if (aux_filename == NULL) {
        print("Error recieving the stamped object :(\n");
        print(MSG_SOCKET_ERROR);// TODO cal?
        connClose(conn);
        return 0;
    }
    print(MSG_STAMP_RECIEVED);

    if (COMM_recieveMsg(conn->fd, &msg) <= 0) {
        print(MSG_SOCKET_ERROR);
        connClose(conn);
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
    VOY_saveVoyage(odysseus_config.files_path, voyage);

    return 1;
}

/**
 * Fa el protocoll de CLAIM d'un Voyage
 * @param conn Connexió amb el nom i FD del socket d la Illa
 * @param files_dir path de la carpeta on aquest Odysseus gurardarà els fitxers
 * @param voyage Voyage actiu
 * @return Recompensa del voyage (# enter positiu) en gold, 0 si error
 */
int claimVoyageReward(Connection *conn, char *files_dir, VOY_Voyage voyage) {
    char *buf;
    COMM_Message msg;

    asprintf(&buf, MSG_PRESENTING_OBJ, voyage.object_name);
    print(buf);
    free(buf);

    asprintf(&buf, "%d", voyage.id);
    if  (COMM_sendMessage(conn->fd, COMM_CLAIM, 0x00, buf) <= 0) {
        free(buf);
        print(MSG_SOCKET_ERROR);
        connClose(conn);
        return 0;
    }
    free(buf);

    char *full_path;
    asprintf(&full_path, "%s/%s", files_dir, voyage.obj_filename);
    if (!TRANSFER_send(conn->fd, full_path, TRANS_TAG_CLAIM, 0x00)) {
        free(full_path);
        print("CLAIM: Transfer error!\n");
        return 0;
    }
    free(full_path);
    print("Object transferred correctly.\n");

    if (COMM_recieveMsg(conn->fd, &msg) <= 0) {
        print(MSG_SOCKET_ERROR);
        connClose(conn);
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

/**
 * Mostra l'estat actual de l'Odysseus.
 * @param config punter a la configuració de l'Odysseus
 * @param stock punter a l'stock de l'Odysseus
 * @param voyage punter al voyage actiu
 * @param location_name nom de la ubicació actual
 */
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
    signal(SIGPIPE, SIG_IGN); // per a q read() / write() a un FD tancat retorni -1 en comptes de petar el programa

    // Configs i inits

    g_island_conn = connInit();

    int fd = open(config_file, O_RDONLY);
    if (fd < 0) {
        asprintf(&buffer, "Cannot open configuration file '%s'\n", config_file);
        print(buffer);
        free(buffer);
        return -1;
    }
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
            freeConfig(&odysseus_config);
            return -1;
        }
    }

    VOY_Voyage voyage;
    if (!VOY_loadVoyage(odysseus_config.files_path, &voyage)) voyage = VOY_initVoyage();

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
                if (connGetLocation(g_island_conn) == LOCATION_ITHACA) {
                    print("Already connected to Ithaca\n");
                    break;
                }
                // Si esta en una illa, marxa primer
                if (connGetLocation(g_island_conn) == LOCATION_ISLAND) {
                    if (!exitIsland(g_island_conn.fd, g_island_conn.name)) {
                        asprintf(&buffer, "Unable to leave %s.\n", g_island_conn.name);
                        print(buffer);
                        free(buffer);
                        break;
                    }
                    connClose(&g_island_conn);
                    print("Returning directly to Ithaca...\n");
                }

                // connexio socket
                int socket_fd = COMM_clientConnectSocket(odysseus_config.ithaca_ip, odysseus_config.ithaca_port);
                if (socket_fd == -1) {
                    asprintf(&buffer, "Can't connect to Ithaca on %s:%d\n", odysseus_config.ithaca_ip, odysseus_config.ithaca_port);
                    print(buffer);
                    free(buffer);
                    break;
                }
                g_island_conn.fd = socket_fd;
                g_island_conn.name = strdup(STR_ITHACA);

                if (!handshakeIthaca(g_island_conn.fd, odysseus_config.name)) {
                    print(MSG_SOCKET_ERROR);
                    connClose(&g_island_conn);
                    break;
                }
                print("Connected to Ithaca.\n");
                break;

            case OPTN_LIST_VOYAGES:
                if (connGetLocation(g_island_conn) != LOCATION_ITHACA || voyage.status != VOYAGE_NONE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                if (listVoyages(g_island_conn.fd) == ERR_SOCKET) {
                    print(MSG_SOCKET_ERROR);
                    connClose(&g_island_conn);
                }
                break;

            case OPTN_ACCEPT:
                if (connGetLocation(g_island_conn) != LOCATION_ITHACA || voyage.status != VOYAGE_NONE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                int voyage_id = atoi(cmd_args[1]);

                // Accepta la missió
                acceptVoyage(&g_island_conn, voyage_id, &voyage, odysseus_config.files_path);
                if (voyage.status == VOYAGE_ACTIVE) {
                    VOY_saveVoyage(odysseus_config.files_path, &voyage);
                    asprintf(&buffer, "Voyage %d accepted.\nDestination: %s.\n", voyage.id, voyage.destination);
                    print(buffer);
                    free(buffer);
                }
                break;

            case OPTN_SAIL:
                if (connGetLocation(g_island_conn) == LOCATION_NONE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                char *dest_name = cmd_args[1];
                // AEAEA --> Aeaea
                UTILS_toLowerCase(dest_name);
                dest_name[0] = dest_name[0] - ('a' - 'A');
                // Comprova q no sigui la mateixa illa
                if (!strcmp(g_island_conn.name, dest_name)) {
                    asprintf(&buffer, "Already on %s.\n", dest_name);
                    print(buffer);
                    free(buffer);
                    break;
                }

                // Comprova si és adjacent la illa
                if (!canSailTo(g_island_conn.name, dest_name, &map)) {
                    asprintf(&buffer, MSG_CANT_SAIL, dest_name);
                    print(buffer);
                    free(buffer);
                    break;
                }
                // Surt de la illa
                if (!exitIsland(g_island_conn.fd, g_island_conn.name)) {
                    asprintf(&buffer, "Unable to leave %s.\n", g_island_conn.name);
                    print(buffer);
                    free(buffer);
                    break;
                }
                connClose(&g_island_conn);
                // Es connecta a la nova
                char *ip = NAV_getIP(&map, dest_name);
                int port = NAV_getPort(&map, dest_name);
                if (!sailToIsland(dest_name, ip, port, odysseus_config.name, &g_island_conn)) {
                    if (!g_lost_at_sea) print(MSG_SOCKET_ERROR);
                    connClose(&g_island_conn);
                }
                MRKT_resetMarket(&market);
                break;

            case OPTN_MAP:
                NAV_printMap(&map);
                break;

            case OPTN_LIST_MARKET:
                if (connGetLocation(g_island_conn) != LOCATION_ISLAND) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                //if (!MRKT_isEmpty(&market)) MRKT_resetMarket(&market); // (ja ho fa a dintre de la funcio)
                if (listMarket(g_island_conn.fd, g_island_conn.name, &market, LIST_MRKT_VERBOSE) == ERR_SOCKET) {
                    print(MSG_SOCKET_ERROR);
                    connClose(&g_island_conn);
                }
                break;

            case OPTN_BUY:
                if (connGetLocation(g_island_conn) != LOCATION_ISLAND) {
                    print("You are not on an island.\n");
                    break;
                }

                if (MRKT_isEmpty(&market)) {
                    // fer list market d'strangis
                    if (listMarket(g_island_conn.fd, g_island_conn.name, &market, LIST_MRKT_SILENT) != NO_ERR) {
                        print(MSG_SOCKET_ERROR);
                        connClose(&g_island_conn);
                        break;
                    }
                }
                buyProduct(&g_island_conn, cmd_args[1], atoi(cmd_args[2]), &odysseus_stock, &market);
                STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                break;

            case OPTN_BUY_MAP:
                if (connGetLocation(g_island_conn) != LOCATION_ISLAND) {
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
                if (buyMap(&g_island_conn, map_amount, &map)) {
                    STOCK_spendGold(&odysseus_stock, 50);
                    STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                }
                break;

            case OPTN_SELL:
                if (connGetLocation(g_island_conn) != LOCATION_ISLAND) {
                    print("You are not on an island.\n");
                    break;
                }
                
                if (sellProduct(&g_island_conn, cmd_args[1], atoi(cmd_args[2]), &odysseus_stock)) {
                    STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                }
                break;

            case OPTN_STATUS:
                showStatus(
                    &odysseus_config,
                    &odysseus_stock,
                    &voyage,
                    (connGetLocation(g_island_conn) == LOCATION_NONE ? "None" : g_island_conn.name)
                );
                break;

            case OPTN_DELIVER:
                if (connGetLocation(g_island_conn) != LOCATION_ISLAND || voyage.status != VOYAGE_ACTIVE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                if (strcmp(voyage.destination, g_island_conn.name) != 0) {
                    print("You haven't reached your destination yet!\n");
                    break;
                }
                deliverAndGetSignedObject(&g_island_conn, odysseus_config.files_path, &voyage);
                break;

            case OPTN_CLAIM:
                if (connGetLocation(g_island_conn) != LOCATION_ITHACA || voyage.status == VOYAGE_NONE) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                int reward = claimVoyageReward(&g_island_conn, odysseus_config.files_path, voyage);
                if (reward > 0) {
                    STOCK_addGold(&odysseus_stock, reward);
                    STOCK_saveStock(odysseus_config.files_path, &odysseus_stock);
                    // Reseteja el viatje per poder-ne fer un altre :)
                    VOY_resetVoyage(odysseus_config.files_path, &voyage);
                }
                break;
        }

        UTILS_freeStrings(cmd_args, arg_count);
        free(command);
    }
    // Arriba aqui després de Ctrl+C (SIGINT) / Timeout SIGALRM --> triggereja SIGINT

    // Persistencia del status d'Odysseus
    if (g_lost_at_sea || (STOCK_getGold(&odysseus_stock) == 0 && STOCK_getTotalProvisions(&odysseus_stock) == 0)) {
        STOCK_resetStock(odysseus_config.files_path);
        VOY_resetVoyage(odysseus_config.files_path, &voyage);

        asprintf(&buffer, ">>> No resources left. %s failed the voyage.\n", odysseus_config.name);
        print(buffer);
        free(buffer);
    } else {
        // Guarda stock
        print(">>> Saving stock data...\n");
        if (STOCK_saveStock(odysseus_config.files_path, &odysseus_stock)) print(">>> Stock data saved.\n");
        else print("Error saving current stock.\n");
        // Guarda missió si la té ACTIVA / DELIVERED
        if (voyage.status == VOYAGE_NONE) VOY_resetVoyage(odysseus_config.files_path, &voyage);
        else {
            print(">>> Saving voyage data...\n");
            if (VOY_saveVoyage(odysseus_config.files_path, &voyage)) print(">>> Voyage data saved.\n");
            else print("Error saving current voyage.\n");
        }
    }
    
    connClose(&g_island_conn);
    NAV_resetMap(&map);
    MRKT_resetMarket(&market);
    STOCK_freeStock(&odysseus_stock);
    VOY_freeVoyage(&voyage);
    freeConfig(&odysseus_config);

    return 0;
}