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
#include "market.h"

#define STR_ITHACA "Ithaca"
#define STR_AEAEA "Aeaea"
#define STR_MAP "MAP"

#define ODY_ERR_SOCKET -1
#define ODY_ERR_MEMORY -2
#define ODY_NO_ERR 0

// missatges
#define MSG_USAGE "Usage: ./Odysseus <config.dat>\n"
#define MSG_COMMAND_OK "Command OK\n"
#define MSG_COMMAND_UNAVAIL "Command Unavailable\n"

#define MSG_HARBOR_FULL "The harbor is full. We drop anchor and wait.\n"
#define MSG_CONSUME_RATION "\n>>> The crew consumes another ration.\n"
#define MSG_EXHAUSTED_PROVISIONS "\nThe crew has run out of provisions.\n"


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

    int gold;
    int product_count;
    Product *products;
} Odysseus;

typedef struct {
    int id;
    char *object;
    char *destination;  // Nom de la illa destí
    int reward;
} Voyage;


/// vars globals
Odysseus odysseus;
int running = 1;
int waiting_dock = 0;


/**
 * Handler del signal Ctrl+C
 */
void handleSIGINT() {
    // Tanca el FD 0 per deixar d'esperar l'ENTER
    //todo: tancar sockets oberts (sino es pot quedar bloquejat en un read())
    close(STDIN_FILENO);
    print("\n");
    running = 0;
}

/**
 * Calcula els Kg restants de provisions d'Odysseus
 * @param products array de productes de la bodega d'Odysseus
 * @param count # de productes a `products`
 * @return Kg restants de provisions
 */
int getTotalProvisions(Product *products, int count) {
    int total_kg = 0;
    for (int i = 0; i < count; i++) total_kg += products[i].amount;
    return total_kg;
}

/**
 * Handler del SIGALRM
 */
void handleSIGALRM() {
    ///TODO:restar 7 Kg d'aliments (heurística a escollir)
    if (!waiting_dock) return;
    // else:
    alarm(5);

    char *buffer;

    int hits = 0;   // Kg totals restats
    int fails = 0;  // faults consecutius
    int i = 0;
    while (hits < 7 || fails < odysseus.product_count) {
        if (odysseus.products[i].amount > 0) {
            odysseus.products[i].amount--;
            hits++;
            fails = 0;
        } else {
            fails++;
        }
        i++;
        if (i >= odysseus.product_count) i = 0;
    }

    if (fails < odysseus.product_count) {
        int provisions = getTotalProvisions(odysseus.products, odysseus.product_count);
        print(MSG_CONSUME_RATION);
        asprintf(&buffer, "Provisions remaining: %d kg\n", provisions);
        print(buffer);
        free(buffer);
    } else {
        print(MSG_EXHAUSTED_PROVISIONS);
        asprintf(&buffer, "Odysseus %s has been lost at sea.\n", odysseus.name);
        print(buffer);
        free(buffer);
        waiting_dock = 0;
        ///TODO: tancar algun socket (el de la illa... ?)
        //raise(SIGINT); ?????????
    }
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
            config->gold = atoi(aux);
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
///TODO: repensar si posar directament al MAIN!! (missatges d'error fent servir <Reason>) + tancar socket si hi ha errors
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
        asprintf(&buffer, "[debug] Unrecognized message type 0x%02x\n", msg.type);
        print(buffer);
        free(buffer);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, "[debug] Response error \"%s\" with flags 0x%02x\n", msg.data, msg.flags);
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

    int alarm_set = 0;

    bytes = COMM_sendMessage(socket_fd, COMM_DOCK, 0x00, odysseus_name);
    if (bytes <= 0) {
        print("[debug] Communication error\n");
        return 0;
    }
    COMM_Message msg;
    do {
        bytes = COMM_recieveMsg(socket_fd, &msg);
        if (bytes <= 0) {
            print("[debug] Communication error\n");
            return 0;
        }

        if (msg.type != COMM_DOCK) {
            asprintf(&buffer, "[debug] Unrecognized mesage type 0x%02x\n", msg.type);
            print(buffer);
            free(buffer);
            return 0;
        }
        if (msg.flags != COMM_RESPONSE) {
            asprintf(&buffer, "[debug] Response error \"%s\" with flags 0x%02x\n", msg.data, msg.flags);
            print(buffer);
            free(buffer);
            return 0;
        }
        // msg.flags == COMM_RESPONSE 0x80
        if (!alarm_set) alarm(5);
    } while (strcmp(msg.data, COMM_DATA_DOCKED) != 0);

    return 1;
}

/**
 * Fa la descinnexió d'Ithaca segons el protocol de comunicació i tanca el socket
 * @param socket_fd FD del socket d'Ithaca
 * @param island_name nom de la illa actual
 * @return `1` si s'ha pogut desconnectar, `0` si no s'ha desconnectat.
 */
int exitIsland(int socket_fd, char *island_name) {
    char *buffer;
    int bytes;

    // 0x16 per Island genèrica, 0x05 per Ithaca
    uint8_t msg_type = COMM_SAIL;
    if (strcmp(island_name, STR_ITHACA) == 0) msg_type = COMM_DISCONNECT;

    bytes = COMM_sendMessage(socket_fd, msg_type, 0x00, "");
    if (bytes <= 0) {
        print("[debug] Connection error");
        return 0;
    }
    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("[debug] Connection error\n");
        return 0;
    }

    if (msg.type != msg_type) {
        asprintf(&buffer, "[debug] Message type 0x%02x unrecognized\n", msg.type);
        print(buffer);
        free(buffer);
        return 0;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, "[debug] Response error \"%s\" with flags 0x%02x\n", msg.data, msg.flags);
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
    v->object = strdup(split_data[2]);
    v->destination = strdup(split_data[3]);
    v->reward = atoi(split_data[4]);

    UTILS_freeStrings(split_data, num_splits);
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
            print("[debug] Read error. Truncating voyage list\n");
            break;
        }
        if (msg.type != COMM_LIST_VOYAGES) {
            asprintf(&buffer, "[debug] Message type 0x%02x unrecognized\n", msg.type);
            print(buffer);
            free(buffer);
            break;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buffer, "[debug] Response error with flags 0x%02x\n", msg.flags);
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
        printf(buffer);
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

int performListMarket(int socket_fd, char *island_name, MRKT_Market *market) {
    char *buffer;
    
    if (COMM_sendMessage(socket_fd, COMM_LIST_MARKET, 0x00, "") == -1) {
        print("Connection error\n");
        return ODY_ERR_SOCKET;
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
    int count = 0;

    MRKT_resetMarket(market);

    do {
        int bytes = COMM_recieveMsg(socket_fd, &msg);
        if (bytes <= 0) {
            print("[debug] Read error. Truncating market list.\n");
            break;
        }
        if (msg.type != COMM_LIST_MARKET) {
            asprintf(&buffer, "[debug] Message type 0x%02x unrecognized\n", msg.type);
            print(buffer);
            free(buffer);
            break;
        }
        if (msg.flags == COMM_RESPONSE_ERR) {
            asprintf(&buffer, "[debug] Response error with flags 0x%02x\n", msg.flags);
            print(buffer);
            free(buffer);
            break;
        }
        //debug
        /*asprintf(&buffer, "[debug] trama: <%s>\n", msg.data);
        print(buffer);
        free(buffer);*/

        int num_splits;
        char **split_data = UTILS_splitString(msg.data, &num_splits, '&');
        if (split_data == NULL) {
            print("[debug] Mem error\n");
            return ODY_ERR_MEMORY;
        }
        if (num_splits != 5) {
            print("[debug] Response format error\n");
            UTILS_freeStrings(split_data, num_splits);
            return ODY_NO_ERR;
        }

        index = atoi(split_data[0]);
        total = atoi(split_data[1]);

        char *name = split_data[2];
        int amount = atoi(split_data[3]);
        int price = atoi(split_data[4]);

        // mostra item de la llista
        if (strcmp(name, STR_MAP) != 0) asprintf(&buffer, "%-16s%4d kg %4d gold/kg\n", name, amount, price); // 36
        else asprintf(&buffer, "%-16s\t\t\t%4d gold\n", name, price);
        print(buffer);
        free(buffer);

        MRKT_addProduct(market, name, price);

        // (primera volta: ) malloc *market (fent servir <total>)
        UTILS_freeStrings(split_data, num_splits);
    } while (index < total);

    //debug
    asprintf(&buffer, "[debug] index=%d, total=%d, count(# read)=%d\n", index, total, count);
    print(buffer);
    free(buffer);

    return ODY_NO_ERR;
}

void printProvisions(Product *products, int count) {
    char *buffer;

    print("\nCargo:\n");
    for (int i = 0; i < count; i++) {
        if (products[i].amount > 0) {
            asprintf(&buffer, "%s: %d kg\n", products[i].name, products[i].amount);
            print(buffer);
            free(buffer);
        }
    }

    asprintf(&buffer, "Total provisions: %d kg\n", getTotalProvisions(products, count));
    print(buffer);
    free(buffer);
}

/**
 * Afegeix un producte / stock d'un producte a la bodega i descompta el cost corresponent.
 * @param odysseus struct Odysseus corresponent a aquest procés
 * @param product_name nom del producte comprat
 * @param amount kg del producte comprat
 * @param cost cost total dels kg de producte comprats
 * @return `ODY_NO_ERR` si tot ok, `ODY_ERR_MEM` si hi ha errors de memoria dinamica
 */
int addProduct(Odysseus *odysseus, char *product_name, int amount, int cost) {

    for (int i = 0; i < odysseus->product_count; i++) {
        if (strcmp(odysseus->products[i].name, product_name) == 0) {
            // Producte existent
            odysseus->products[i].amount += amount;
            odysseus->gold -= cost;
            return ODY_NO_ERR;
        }
    }

    odysseus->products = (Product *)realloc(odysseus->products, sizeof(Product) * (odysseus->product_count + 1));
    if (odysseus->products == NULL) {
        print("[debug] Caca memory error addProduct\n");
        return ODY_ERR_MEMORY;
    }
    // Nou producte
    Product p;
    p.name = strdup(product_name);
    p.amount = amount;
    odysseus->products[odysseus->product_count++] = p;
    odysseus->gold -= cost;
    return ODY_NO_ERR;
}

/**
 * @return ODY_ERR_SOCKET si hi ha hagut un error de connexió amb el socket. Sino ODY_NO_ERR.
 */
int performBuyProduct(int socket_fd, char *product, int amount, Odysseus *odysseus, MRKT_Market *market) {
    char *buffer;
    int bytes;

    int total_price = MRKT_getProductPrice(market, product) * amount;
    if (total_price > odysseus->gold) {
        asprintf(&buffer, "Cannot buy %s x%d (%d gold). Not enough gold!\n", product, amount, total_price);
        print(buffer);
        free(buffer);
        return ODY_NO_ERR;
    }

    asprintf(&buffer, "%s&%d", product, amount);   // <product>&<amount>
    print(buffer);//DEBUG
    bytes = COMM_sendMessage(socket_fd, COMM_BUY, 0x00, buffer);
    free(buffer);
    if (bytes == -1) {
        print("[debug] Connection error\n");
        return ODY_ERR_SOCKET;
    }

    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("[debug] Communication error\n");
        return ODY_ERR_SOCKET;
    }
    if (msg.type != COMM_BUY) {
        asprintf(&buffer, "[debug] Unrecognized message type 0x%02x\n", msg.type);
        print(buffer);
        free(buffer);
        return ODY_NO_ERR;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, "[debug] Response error \"%s\" with flags 0x%02x\n", msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return ODY_NO_ERR;
    }

    // OK&<product>&<amount>&<cost>
    int split_count;
    char **splits = UTILS_splitString(msg.data, &split_count, '&');
    if (splits == NULL) {
        print("[debug] Memory error.\n");
        return ODY_ERR_MEMORY;
    }
    if (split_count != 4) {
        print("[debug] Response format error.\n");
        UTILS_freeStrings(splits, split_count);
        return ODY_NO_ERR;
    }
    
    char *final_product = splits[1];
    int final_amount = atoi(splits[2]);
    int final_cost = atoi(splits[3]);

    if (addProduct(odysseus, final_product, final_amount, final_cost) == ODY_ERR_MEMORY) return ODY_ERR_MEMORY;
    
    asprintf(&buffer, "Bought %d kg of %s for %d gold\n", final_amount, final_product, final_cost);
    print(buffer);
    free(buffer);

    UTILS_freeStrings(splits, split_count);
    return ODY_NO_ERR;
}

int sellProduct(int socket_fd, char *product_name, int sell_amount, Odysseus *odysseus) {
    char *buffer;
    char *aux;
    
    // Busca el producte i comprova si hi ha stock
    Product *stock_product;
    int found = 0;
    for (int i = 0; i < odysseus->product_count && !found; i++) {
        aux = UTILS_dupToUpperCase(odysseus->products[i].name);
        UTILS_toUpperCase(product_name);
        if (aux == NULL) return ODY_ERR_MEMORY;/// ???????????
        if (strcmp(product_name, aux) == 0) {
            found = 1;
            stock_product = &(odysseus->products[i]);
            if (sell_amount > stock_product->amount) {
                asprintf(&buffer, "You only have %d kg of %s.\n", stock_product->amount, stock_product->name);
                print(buffer);
                free(buffer);
                free(aux);
                return ODY_NO_ERR;
            }
        }
        free(aux);
    }
    if (!found) {
        asprintf(&buffer, "You don't have any %s\n", product_name);
        print(buffer);
        free(buffer);
        return ODY_NO_ERR;
    }
    // Producte trobat i suficient stock :)

    asprintf(&buffer, "%s&%d", stock_product->name, sell_amount);
    int bytes = COMM_sendMessage(socket_fd, COMM_SELL, 0x00, buffer);
    free(buffer);
    if (bytes == -1) {
        print("[debug] Communication error.\n");
        return ODY_ERR_SOCKET;
    }

    COMM_Message msg;
    bytes = COMM_recieveMsg(socket_fd, &msg);
    if (bytes <= 0) {
        print("[debug] Communication error.\n");
        return ODY_ERR_SOCKET;
    }
    if (msg.type != COMM_SELL) {
        asprintf(&buffer, "[debug] Unrecognized message type 0x%02X\n", msg.type);
        print(buffer);
        free(buffer);
        return ODY_NO_ERR;
    }
    if (msg.flags != COMM_RESPONSE) {
        asprintf(&buffer, "[debug] Response error: data=%s flags=0x%02X\n", msg.data, msg.flags);
        print(buffer);
        free(buffer);
        return ODY_NO_ERR;
    }

    int split_count;
    char **splits = UTILS_splitString(msg.data, &split_count, '&');// OK&<product>&<amount>&<income>
    if (splits == NULL) {
        print("Memory error.\n");
        return ODY_ERR_MEMORY;
    }
    if (split_count != 4) {
        print("Response format error.\n");
        return ODY_NO_ERR;
    }

    
    int income = atoi(splits[3]);

    //UTILS_toUpperCase(splits[1]);
    //aux = UTILS_dupToUpperCase(stock_product->name);  // per fer el match dels noms 100% case-insensitive

    if (strcmp(stock_product->name, splits[1]) == 0 && sell_amount == atoi(splits[2])) {
        stock_product->amount -= sell_amount;
        odysseus->gold += income;

        asprintf(&buffer, "Sold %d kg of %s for %d gold.\n", sell_amount, stock_product->name, income);
        print(buffer);
        free(buffer);
    } else print("[debug] caca no match\n");
    UTILS_freeStrings(splits, split_count);
    return ODY_NO_ERR;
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
        return 1;
    }

    //Odysseus odysseus;
    if (loadConfig(fd, &odysseus) == 0) {
        freeConfig(&odysseus);
        return 1;
    }
    close(fd);

    asprintf(&buffer, "Odysseus %s is ready to sail.\n", odysseus.name);
    print(buffer);
    free(buffer);

    int island_socket = -1;
    int island_connected = 0;
    NAV_Island *current_island = NULL;

    Voyage current_voyage;
    int voyage_set = 0;

    MRKT_Market market = MRKT_newMarket();

    NAV_Map map = NAV_newMap();
    NAV_addIsland(&map, STR_ITHACA, odysseus.ithaca_ip, odysseus.ithaca_port);
    NAV_addAdjacent(&map, STR_ITHACA, STR_AEAEA);
    NAV_addIsland(&map, STR_AEAEA, odysseus.aeaea_ip, odysseus.aeaea_port);//TODO: pulir funcions / returns comprovacions reallocs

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
                if (island_connected == 1 && strcmp(current_island->name, STR_ITHACA) == 0) {//todo: cal??? (ja retornara error)
                    print("Already connected to Ithaca\n");
                    break;
                }
                island_socket = COMM_clientConnectSocket(odysseus.ithaca_ip, odysseus.ithaca_port);
                if (island_socket == -1) {
                    asprintf(&buffer, "Can't connect to Ithaca on %s:%d\n", odysseus.ithaca_ip, odysseus.ithaca_port);
                    print(buffer);
                    free(buffer);
                    break;
                }
                // socket connectat

                island_connected = connectIthaca(island_socket, odysseus.name);
                if (!island_connected) {
                    print("[debug] Couldn't connect to Ithaca\n");
                    close(island_socket);
                    break;
                }
                current_island = NAV_getIsland(&map, STR_ITHACA);
                print("Connected to Ithaca.\n");
                
                break;

            case OPTN_LIST_VOYAGES:
                if (!island_connected || strcmp(current_island->name, STR_ITHACA) != 0) {// todo: cal???
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                //print(MSG_COMMAND_OK);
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
                if (!island_connected || strcmp(current_island->name, STR_ITHACA) != 0) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                // command ok

                int voyage_id = atoi(cmd_args[1]);

                asprintf(&buffer, "%d", voyage_id);
                COMM_sendMessage(island_socket, COMM_ACCEPT, 0x00, buffer);
                free(buffer);
                if (COMM_recieveMsg(island_socket, &msg) == -1) {
                    print("[debug] CACA error read()");
                    break;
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
                if (!voyage_set || !island_connected) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }
                char *dest_name = cmd_args[1];
                // AEAEA --> Aeaea
                UTILS_toLowerCase(dest_name);
                dest_name[0] = dest_name[0] - ('a' - 'A');

                // mirar en el mapa si existeix la illa
                NAV_Island *dest_island = NAV_getIsland(&map, dest_name);
                if (dest_island == NULL) {
                    asprintf(&buffer, ">>> %s is not a known island :(\n", dest_name);
                    print(buffer);
                    free(buffer);
                    break;
                }
                // mira si és adjacent a l'actual
                if (NAV_isAdjacent(&map, current_island->name, dest_name) != 1) {
                    asprintf(&buffer, "We can't sail to %s from here...\n", dest_name);
                    print(buffer);
                    free(buffer);
                    break;
                }
                // es ajacent :)

                asprintf(&buffer, "Leaving %s...\n", current_island->name);
                print(buffer);
                free(buffer);

                if (!exitIsland(island_socket, current_island->name)) {
                    ///TODO: missatge d'error (treurels de dins exitIsland()??)
                    print("[debug] error exitIsland()\n");
                    break;
                }
                // ha exited OK
                island_connected = 0;
                current_island = NULL;
                MRKT_resetMarket(&market);

                asprintf(&buffer, "Sailing to %s...\n", dest_island->name);
                print(buffer);
                free(buffer);

                island_socket = COMM_clientConnectSocket(dest_island->ip, dest_island->port);
                if (island_socket == -1) {
                    asprintf(&buffer, "Can't connect to %s on %s:%d\n", dest_island->name, dest_island->ip, dest_island->port);
                    print(buffer);
                    free(buffer);
                    break;
                }
                island_connected = 1;
                current_island = dest_island;
                asprintf(&buffer, "Connected to %s.\n", current_island->name);
                print(buffer);
                free(buffer);

                if (!connectAndWaitIsland(island_socket, odysseus.name)) {
                    print("[debug] Can't connect to Island\n");//todo: fer be
                    close(island_socket);
                    island_connected = 0;
                    current_island = NULL;
                    break;
                }

                asprintf(&buffer, "%s has granted access to the port.\n", current_island->name);
                print(buffer);
                free(buffer);
                
                break;

            case OPTN_MAP:
                // TODO passar de NAV_Map a array d'SPHRAGIS_Island
                // cridar sphargis map
                print(MSG_COMMAND_OK);
                break;

            case OPTN_LIST_MARKET:
                if (!island_connected || strcmp(current_island->name, STR_ITHACA) == 0) {
                    print(MSG_COMMAND_UNAVAIL);
                    break;
                }

                if (!MRKT_isEmpty(&market)) MRKT_resetMarket(&market);
                performListMarket(island_socket, current_island->name, &market);
                // TODO comprovar ODY_ERR_SOCKET --> close(island_socket)

                break;

            case OPTN_BUY:
                if (!island_connected || strcmp(current_island->name, STR_ITHACA) == 0) {
                    print("You are not on an island.\n");
                    break;
                }
                if (MRKT_isEmpty(&market)) {
                    print("You must first list this island's market.\n\texecute: 'LIST MARKET'\n");
                    break;
                }
                
                if (performBuyProduct(island_socket, cmd_args[1], atoi(cmd_args[2]), &odysseus, &market) == ODY_ERR_SOCKET) {
                    close(island_socket);
                    island_connected = 0;
                    current_island = NULL;
                    MRKT_resetMarket(&market);// TODO revisar ???
                }
                
                break;

            case OPTN_BUY_MAP:
                if (!island_connected || strcmp(current_island->name, STR_ITHACA) == 0) {
                    print("You are not on an island.\n");
                    break;
                }
                char *map_amount = cmd_args[2];

                COMM_sendMessage(island_socket, COMM_BUY_MAP, 0x00, map_amount);
                ///TODO: errors + resposta

                break;

            case OPTN_SELL:
                if (!island_connected) {
                    print("You are not on an island.\n");
                    break;
                }

                if (sellProduct(island_socket, cmd_args[1], atoi(cmd_args[2]), &odysseus) == ODY_ERR_SOCKET) {
                    close(island_socket);
                    island_connected = 0;
                    current_island = NULL;
                }

                break;

            case OPTN_STATUS:
                aux = UTILS_dupToUpperCase(odysseus.name);
                asprintf(&buffer, "--- %s ---\nGold: %d\n", aux, odysseus.gold);
                free(aux);
                print(buffer);
                free(buffer);

                printProvisions(odysseus.products, odysseus.product_count);

                if (voyage_set) {
                    asprintf(&buffer, "\nCurrent voyage: %s -> %s\nReward: %d\n", current_voyage.object, current_voyage.destination, current_voyage.reward);
                    print(buffer);
                    free(buffer);
                } else {
                    print("\nCurrent voyage: None\n");
                }

                if (island_connected) asprintf(&buffer, "\nCurrent location: %s\n", current_island->name);
                else asprintf(&buffer, "\nCurrent location: Unknown\n");
                print(buffer);
                free(buffer);

                break;

            case OPTN_DELIVER:
                print(MSG_COMMAND_OK);
                break;

            case OPTN_CLAIM:
                print(MSG_COMMAND_OK);
                break;
        }

        UTILS_freeStrings(cmd_args, arg_count);
        //for (int i = 0; i < arg_count; i++) free(cmd_args[i]);
        //free(cmd_args);
        free(command);
    }

    if (voyage_set) freeVoyage(current_voyage);
    NAV_resetMap(&map);
    MRKT_resetMarket(&market);
    freeConfig(&odysseus);

    return 0;
}