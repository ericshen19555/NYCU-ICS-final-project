#include "common.h"
#include "command.h"
#include "command_hash/command_hash.h"
#include <stdio.h>

#include "cart.h"
#include "data_struct/map.h"

#define MAX_LINE_LEN 130

#define PARSE_ARG(x) \
    char *x = strtok_r(NULL, SPACES, &tok_state); \
    if (NULL_then_fuck(x, FUCK_INPUT_ARGUMENT)) return FUCK;

char input_line[MAX_LINE_LEN];
const char SPACES[] = " \t\n\v\f\r";

bool NULL_then_fuck(const void *ptr, const char *FUCK_msg) {
    if (ptr == NULL) {
        if (FUCK_msg) FUCKING(FUCK_msg);
        return true;
    }
    return false;
}

struct StoreCtx {  // TODO: feat SAVE, LOAD. extract to `store.h`
    struct Map *carts;
    struct Map *products;
    // ??? batch
};

static enum Result commands_handler(struct StoreCtx *ctx) {
    if (NULL_then_fuck(fgets(input_line, MAX_LINE_LEN, stdin), FUCK_READING_LINE)) return FUCK;
    input_line[strcspn(input_line, "\n")] = '\0';  // remove `\n` from idiot `fgets`
    char *tok_state = NULL;
    char *command = strtok_r(input_line, SPACES, &tok_state);
    if (NULL_then_fuck(command, FUCK_INPUT_LINE)) return FUCK;
    struct Command *res = lookup_command(command, strlen(command));
    if (NULL_then_fuck(res, FUCK_INPUT_COMMAND)) return FUCK;
    switch (res->id) {
        case CMD_IMPORT: {
            char *file = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: IMPORT (from stock) -> get product by id -> ???
            printf("OK IMPORT ");
            break;
        }
        case CMD_PRICE: {
            PARSE_ARG(pid_str); PARSE_ARG(price_str);
            // TODO: PRICE (set price) -> get product by id -> ???
            printf("OK PRICE");
            break;
        }
        case CMD_PROMO: {
            PARSE_ARG(A_str); PARSE_ARG(N_str); PARSE_ARG(B_str); PARSE_ARG(P_str);
            // TODO: proper convert function definition for N, P
            // TODO: catching error when coverting types
            struct Product *A = product_from_str(A_str);
            size_t N = strtoull(N_str, NULL, 10);
            struct Product *B = product_from_str(B_str);
            Percent P = strtol(P_str, NULL, 10);
            set_promo(A, N, B, P);
            puts("OK PROMO");
            break;
        }
        case CMD_CART: {
            PARSE_ARG(cid);
            struct Cart *cart = new_cart(cid);
            (void)cart;  // store in global context?
            break;
        }
        case CMD_ADD: {
            PARSE_ARG(cid); PARSE_ARG(pid); PARSE_ARG(qty_str);
            struct Cart *cart = NULL;  // TODO: find cart by cid
            size_t qty = 0;  // TODO: qty_str -> qty
            cart_add(cart, pid, qty);
            break;
        }
        case CMD_CHECKOUT: {
            PARSE_ARG(cid);
            struct Cart *cart = NULL;  // TODO: find cart by cid
            cart_checkout(cart);
            break;
        }
        case CMD_QUERY: {
            PARSE_ARG(qid);
            // TODO: QUERY (product in stock) -> ???
            break;
        }
        case CMD_REPORT: {
            // TODO: REPORT (money) -> ???
            break;
        }
        case CMD_SAVE: {
            char *file = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: SAVE (sys state without cart) -> ???
            puts("OK SAVE");
            break;
        }
        case CMD_LOAD: {
            char *file = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: LOAD (sys state without cart) -> ???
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
    struct StoreCtx ctx;
    enum Result res;
    while (true) {
        res = commands_handler(&ctx);
        if (res == FUCK || res == QUIT) break;
    }
    return res;
}
