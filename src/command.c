#include "common.h"
#include "command.h"

#include <stdio.h>
#include "command_hash/command_hash.h"
#include "cart.h"
#include "prod.h"
#include "promotion.h"
#include "valuation.h"
#include "data_struct/map.h"

#define MAX_LINE_LEN 128
#define MAX_LINE_SIZ (MAX_LINE_LEN + 2)

#define PARSE_ARG(x) \
    char *x = strtok_r(NULL, SPACES, &tok_state); \
    if (NULL_then_fuck(x, FUCK_INPUT_ARGUMENT)) return FUCK;

char input_line[MAX_LINE_SIZ];
const char SPACES[] = " \t\n\v\f\r";

struct Store {  // TODO: feat SAVE, LOAD. extract to `store.h`
    struct Promo *promo;
    struct Map *carts;  // Map[cid*, cart*]
    struct Map *prods;  // Map[pid*, prod*]
};

struct Prod *find_prod(struct Map *prods, char *pid) {
    struct MapEntry *entry = map_find(prods, pid);
    if (entry == map_end(prods)) return NULL;
    return map_entry_val(prods, entry);
}

struct Prod *find_cart(struct Map *carts, char *cid) {
    struct MapEntry *entry = map_find(carts, cid);
    if (entry == map_end(carts)) return NULL;
    return map_entry_val(carts, entry);
}

static enum Result commands_handler(struct Store *store) {
    struct Map *carts = store->carts;
    struct Map *prods = store->prods;
    if (NULL_then_fuck(fgets(input_line, MAX_LINE_SIZ, stdin), FUCK_READING_LINE)) return FUCK;
    input_line[strcspn(input_line, "\n")] = '\0';  // remove `\n` from idiot `fgets`
    char *tok_state = NULL;
    char *command = strtok_r(input_line, SPACES, &tok_state);
    if (NULL_then_fuck(command, FUCK_INPUT_LINE)) return FUCK;
    struct Command *res = lookup_command(command, strlen(command));
    if (NULL_then_fuck(res, FUCK_INPUT_COMMAND)) return FUCK;
    switch (res->id) {
        case CMD_IMPORT: {
            char *file_path = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file_path, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: IMPORT (from stock) -> get prod by id -> batch.h
            printf("OK IMPORT ");
            break;
        }
        case CMD_PRICE: {
            PARSE_ARG(pid); PARSE_ARG(price_str);
            struct Prod *prod = find_prod(prods, pid);
            if (NULL_then_err(prod, ERR_NO_PROD)) break;
            Price price = price_from_str(price_str);
            prod_set_price(prod, price);
            break;
        }
        case CMD_PROMO: {
            PARSE_ARG(Aid); PARSE_ARG(N_str); PARSE_ARG(Bid); PARSE_ARG(P_str);
            if (prod_equal_pid(Aid, Bid)) {
                FUCKING(FUCK_PROMO_SAME_PROD);
                return FUCK;
            }
            struct Prod *A = map_entry_val(prods, Aid);
            struct Prod *B = map_entry_val(prods, Bid);
            if (NULL_then_fuck(A, FUCK_PROMO_NO_PROD)) return FUCK;
            if (NULL_then_fuck(B, FUCK_PROMO_NO_PROD)) return FUCK;
            size_t N = qty_from_str(N_str);
            Percent P = strtol(P_str, NULL, 10);  // TODO: proper convert function
            promo_set(store->promo, A, N, B, P);
            break;
        }
        case CMD_CART: {
            PARSE_ARG(cid);
            struct Cart *cart = new_cart(cid);
            if (cart == NULL) return FUCK;  // fucking in new_cart
            struct MapEntry *cart_entry = map_assign(carts, cart_id(cart), cart);
            if (NULL_then_fuck(cart_entry, FUCK_OOM)) {
                free_cart(cart);
                return FUCK;
            }
            break;
        }
        case CMD_ADD: {
            PARSE_ARG(cid); PARSE_ARG(pid); PARSE_ARG(qty_str);
            struct Cart *cart = find_cart(carts, cid);
            if (NULL_then_err(cart, ERR_NO_CART)) break;
            struct Prod *prod = find_prod(prods, pid);
            if (NULL_then_err(prod, ERR_NO_PROD)) break;
            size_t qty = qty_from_str(qty_str);
            if (!cart_add(cart, prod, qty)) return FUCK;  // fucking OOM in cart_add
            break;
        }
        case CMD_CHECKOUT: {
            PARSE_ARG(cid);
            struct Cart *cart = find_cart(carts, cid);
            if (NULL_then_err(cart, ERR_NO_CART)) break;
            cart_checkout(cart);
            break;
        }
        case CMD_QUERY: {
            PARSE_ARG(pid);
            struct Prod *prod = find_prod(prods, pid);
            if (NULL_then_err(prod, ERR_NO_PROD)) break;
            prod_query(prod);
            break;
        }
        case CMD_REPORT: {
            report(prods);
            break;
        }
        case CMD_SAVE: {
            char *file_path = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file_path, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: SAVE (sys state without cart) -> Store, `store.h`
            puts("OK SAVE");
            break;
        }
        case CMD_LOAD: {
            char *file_path = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file_path, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: LOAD (sys state without cart) -> Store, `store.h`
            puts("OK LOAD");
            break;
        }
        case CMD_QUIT:
            puts("BYE");
            return QUIT;
        default:
            FUCKING(FUCK_INPUT_COMMAND);
            return FUCK;
    }
    if (tok_state != NULL) {
        FUCKING(FUCK_INPUT_ARGUMENT);
        return FUCK;
    }
    return OK;
}

enum Result command_loop(void) {
    struct Promo *promo = new_promo();
    struct Map *carts = new_map(sizeof(char *), sizeof(struct Cart *), cart_hash_cid, cart_equal_cid, NULL, free_cart);
    struct Map *prods = new_map(sizeof(char *), sizeof(struct Prod *), prod_hash_pid, prod_equal_pid, NULL, free_prod);
    if (NULL_then_fuck(promo, FUCK_OOM) || NULL_then_fuck(carts, FUCK_OOM) || NULL_then_fuck(prods, FUCK_OOM)) {
        free_map(carts);
        free_map(prods);
        return FUCK;
    }
    struct Store store = {
        .promo = promo,
        .carts = carts,
        .prods = prods
    };
    enum Result res;
    while (true) {
        res = commands_handler(&store);
        if (res == FUCK || res == QUIT) break;
    }
    free_map(carts);
    free_map(prods);
    return res;
}
