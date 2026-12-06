#include "common.h"
#include "command.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command_hash/command_hash.h"
#include "store.h"
#include "cart.h"
#include "prod.h"
#include "promotion.h"
#include "valuation.h"
#include "data_struct/map.h"

#define MAX_LINE_LEN 128
#define MAX_LINE_SIZ (MAX_LINE_LEN + 2)

#define PARSE_ARG() ({                                                  \
    char *_tok = strtok_r(NULL, SPACES, &tok_state);                    \
    if (NULL_then_fuck((_tok), FUCK_INPUT_ARGUMENT)) return LOOP_FUCK;  \
    _tok;                                                               \
})

char input_line[MAX_LINE_SIZ];
const char SPACES[] = " \t\n\v\f\r";

static enum Result file_open(const char *file_path, const char *mode, FILE **out_fp) {
    if (NULL_then_fuck(file_path, FUCK_INPUT_ARGUMENT)) return RES_FUCK;
    FILE *fp = fopen(file_path, mode);
    if (NULL_then_err(fp, ERR_FILE_OPEN)) return RES_ERR;
    *out_fp = fp;
    return RES_OK;
}

static enum LoopAction commands_handler(struct Store *store) {
    struct Promo *promo = store_promo(store);
    struct Map   *carts = store_carts(store);
    struct Map   *prods = store_prods(store);
    if (NULL_then_fuck(fgets(input_line, MAX_LINE_SIZ, stdin), FUCK_READING_LINE)) return LOOP_FUCK;
    input_line[strcspn(input_line, "\n")] = '\0';  // remove `\n` from idiot `fgets`
    char *tok_state = NULL;
    char *command = strtok_r(input_line, SPACES, &tok_state);
    if (NULL_then_fuck(command, FUCK_INPUT_LINE)) return LOOP_FUCK;
    struct Command *res = lookup_command(command, strlen(command));
    if (NULL_then_fuck(res, FUCK_INPUT_COMMAND)) return LOOP_FUCK;
    switch (res->id) {
        case CMD_IMPORT: {
            char *file_path = tok_state; tok_state = NULL;
            FILE *fp = NULL;
            enum Result open_res = file_open(file_path, "r", &fp);
            if (open_res == RES_FUCK) return LOOP_FUCK;
            if (open_res == RES_ERR)  break;
            enum Result store_res = store_import(store, fp);  // fucking in store_import
            fclose(fp);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            break;
        }
        case CMD_PRICE: {
            char *pid = PARSE_ARG(), *price_str = PARSE_ARG();
            struct Prod *prod = find_prod(prods, pid);
            if (NULL_then_err(prod, ERR_NO_PROD)) break;
            Money price = price_from_str(price_str);
            prod_set_price(prod, price);
            break;
        }
        case CMD_PROMO: {
            char *Aid = PARSE_ARG(), *N_str = PARSE_ARG(), *Bid = PARSE_ARG(), *P_str = PARSE_ARG();
            if (prod_equal_pid(Aid, Bid)) {
                FUCKING(FUCK_PROMO_SAME_PROD);
                return LOOP_FUCK;
            }
            struct Prod *A = map_entry_val(prods, Aid);
            struct Prod *B = map_entry_val(prods, Bid);
            if (NULL_then_fuck(A, FUCK_PROMO_NO_PROD)) return LOOP_FUCK;
            if (NULL_then_fuck(B, FUCK_PROMO_NO_PROD)) return LOOP_FUCK;
            size_t N = qty_from_str(N_str);
            Percent P = strtol(P_str, NULL, 10);  // TODO: proper convert function
            promo_set(promo, A, N, B, P);
            break;
        }
        case CMD_CART: {
            char *cid = PARSE_ARG();
            struct Cart *cart = new_cart(cid);
            if (cart == NULL) return LOOP_FUCK;  // fucking in new_cart
            struct MapEntry *cart_entry = map_assign(carts, cart_id(cart), cart);
            if (NULL_then_fuck(cart_entry, FUCK_OOM)) {
                free_cart(cart);
                return LOOP_FUCK;
            }
            break;
        }
        case CMD_ADD: {
            char *cid = PARSE_ARG(), *pid = PARSE_ARG(), *qty_str = PARSE_ARG();
            struct Cart *cart = find_cart(carts, cid);
            if (NULL_then_err(cart, ERR_NO_CART)) break;
            struct Prod *prod = find_prod(prods, pid);
            if (NULL_then_err(prod, ERR_NO_PROD)) break;
            size_t qty = qty_from_str(qty_str);
            if (qty == 0) {
                FUCKING(FUCK_ZERO_QTY);
                return LOOP_FUCK;
            }
            if (!cart_add(cart, prod, qty)) return LOOP_FUCK;  // fucking OOM in cart_add
            break;
        }
        case CMD_CHECKOUT: {
            char *cid = PARSE_ARG();
            struct Cart *cart = find_cart(carts, cid);
            if (NULL_then_err(cart, ERR_NO_CART)) break;
            cart_checkout(cart, prods, promo);
            map_erase(carts, cid);  // close (free) the cart
            break;
        }
        case CMD_QUERY: {
            char *pid = PARSE_ARG();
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
            FILE *fp = NULL;
            enum Result open_res = file_open(file_path, "w", &fp);
            if (open_res == RES_FUCK) return LOOP_FUCK;
            if (open_res == RES_ERR)  break;
            enum Result store_res = store_save(store, fp);
            fclose(fp);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            break;
        }
        case CMD_LOAD: {
            char *file_path = tok_state; tok_state = NULL;
            FILE *fp = NULL;
            enum Result open_res = file_open(file_path, "r", &fp);
            if (open_res == RES_FUCK) return LOOP_FUCK;
            if (open_res == RES_ERR)  break;
            enum Result store_res = store_load(store, fp);
            fclose(fp);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            break;
        }
        case CMD_QUIT:
            puts("BYE");
            return LOOP_QUIT;
        default:
            FUCKING(FUCK_INPUT_COMMAND);
            return LOOP_FUCK;
    }
    if (tok_state != NULL) {
        FUCKING(FUCK_INPUT_ARGUMENT);
        return LOOP_FUCK;
    }
    return LOOP_OK;
}

enum LoopAction command_loop(void) {
    struct Store *store = new_store();
    if (NULL_then_fuck(store, FUCK_OOM)) return LOOP_FUCK;
    enum LoopAction loop_res;
    while (true) {
        loop_res = commands_handler(store);
        if (loop_res == LOOP_FUCK || loop_res == LOOP_QUIT) break;
    }
    free_store(store);
    return loop_res;
}
