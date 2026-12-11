#include "common.h"
#include "command.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command_hash/command_hash.h"
#include "store.h"
#include "cart.h"
#include "prod.h"
#include "utils.h"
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

static enum Result file_open(const char *file_path, const char *mode, FILE **out_fp) {
    if (NULL_then_fuck(file_path, FUCK_INPUT_ARGUMENT)) return RES_FUCK;
    FILE *fp = fopen(file_path, mode);
    if (NULL_then_err(fp, ERR_FILE_OPEN)) return RES_ERR;
    *out_fp = fp;
    return RES_OK;
}

static enum LoopAction commands_handler(struct Store *store, FILE *input) {
    if (!readline(input_line, MAX_LINE_SIZ, input)) {
        FUCKING(FUCK_READING_LINE);
        return LOOP_FUCK;
    }
    char *tok_state = NULL;
    char *command_str = strtok_r(input_line, SPACES, &tok_state);
    if (NULL_then_fuck(command_str, FUCK_INPUT_LINE)) return LOOP_FUCK;
    struct Command *command = lookup_command(command_str, strlen(command_str));
    if (NULL_then_fuck(command, FUCK_INPUT_COMMAND)) return LOOP_FUCK;
    enum Result store_res;
    switch (command->id) {
        case CMD_IMPORT: {
            char *file_path = PARSE_ARG();
            FILE *fp = NULL;
            enum Result open_res = file_open(file_path, "r", &fp);
            if (open_res == RES_FUCK) return LOOP_FUCK;
            if (open_res == RES_ERR)  {
                store_res = RES_OK;  // error handled
                break;
            }
            size_t batch_count = 0;
            store_res = store_import(store, fp, &batch_count);  // fucking in store_import
            fclose(fp);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            printf("OK IMPORT %zu\n", batch_count);
            break;
        }
        case CMD_PRICE: {
            char *pid = PARSE_ARG(), *price_str = PARSE_ARG();
            Money price = price_from_str(price_str);
            store_res = store_prod_price(store, pid, price);
            if (store_res == RES_ERR) {
                store_res = RES_OK;  // error handled
                break;
            }
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            printf("OK PRICE %s %" PRIMoney "\n", pid, price);
            break;
        }
        case CMD_PROMO: {
            char *Aid = PARSE_ARG(), *N_str = PARSE_ARG(), *Bid = PARSE_ARG(), *P_str = PARSE_ARG();
            size_t N = qty_from_str(N_str);
            Percent P = strtol(P_str, NULL, 10);  // TODO: proper convert function
            store_res = store_update_promo(store, Aid, N, Bid, P);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            puts("OK PROMO");
            break;
        }
        case CMD_CART: {
            char *cid = PARSE_ARG();
            store_res = store_new_cart(store, cid);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            printf("OK CART %s\n", cid);
            break;
        }
        case CMD_ADD: {
            char *cid = PARSE_ARG(), *pid = PARSE_ARG(), *qty_str = PARSE_ARG();
            size_t qty = qty_from_str(qty_str);
            if (qty == 0) {
                FUCKING(FUCK_ZERO_QTY);
                return LOOP_FUCK;
            }
            size_t total_qty = 0;
            store_res = store_cart_add(store, cid, pid, qty, &total_qty);
            if (store_res == RES_ERR) {
                store_res = RES_OK;  // error handled
                break;
            }
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            printf("OK ADD %s %s %zu\n", cid, pid, total_qty);
            break;
        }
        case CMD_CHECKOUT: {
            char *cid = PARSE_ARG();
            store_res = store_cart_checkout(store, cid);
            if (store_res == RES_ERR) {
                store_res = RES_OK;  // error handled
                break;
            }
            if (store_res == RES_FUCK) return LOOP_FUCK;
            // output RECEIPT in store_cart_checkout
            break;
        }
        case CMD_QUERY: {
            char *pid = PARSE_ARG();
            store_res = store_prod_query(store, pid);
            if (store_res == RES_ERR) {
                store_res = RES_OK;  // error handled
                break;
            }
            if (store_res == RES_FUCK) return LOOP_FUCK;
            // output QUERY result in store_prod_query
            break;
        }
        case CMD_REPORT: {
            store_res = store_report(store);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            // output REPORT in store_report
            break;
        }
        case CMD_SAVE: {
            char *file_path = PARSE_ARG();
            FILE *fp = NULL;
            enum Result open_res = file_open(file_path, "w", &fp);
            if (open_res == RES_FUCK) return LOOP_FUCK;
            if (open_res == RES_ERR)  {
                store_res = RES_OK;  // error handled
                break;
            }
            store_res = store_save(store, fp);
            fclose(fp);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            puts("OK SAVE");
            break;
        }
        case CMD_LOAD: {
            char *file_path = PARSE_ARG();
            FILE *fp = NULL;
            enum Result open_res = file_open(file_path, "r", &fp);
            if (open_res == RES_FUCK) return LOOP_FUCK;
            if (open_res == RES_ERR)  {
                store_res = RES_OK;  // error handled
                break;
            }
            store_res = store_load(store, fp);
            fclose(fp);
            if (store_res == RES_FUCK) return LOOP_FUCK;
            assert(store_res == RES_OK);
            puts("OK LOAD");
            break;
        }
        case CMD_QUIT:
            puts("BYE");
            if (not_eol_then_fuck(tok_state)) return LOOP_FUCK;
            return LOOP_QUIT;
        default:
            FUCKING(FUCK_INPUT_COMMAND);
            return LOOP_FUCK;
    }
    assert(store_res == RES_OK);
    if (not_eol_then_fuck(tok_state)) return LOOP_FUCK;
    return LOOP_OK;
}

enum LoopAction command_loop_stream(FILE *input) {
    struct Store *store = new_store();
    if (NULL_then_fuck(store, FUCK_OOM)) return LOOP_FUCK;
    enum LoopAction loop_res;
    while (true) {
        loop_res = commands_handler(store, input);
        if (loop_res == LOOP_FUCK || loop_res == LOOP_QUIT) break;
    }
    free_store(store);
    return loop_res;
}

enum LoopAction command_loop(void) {
    return command_loop_stream(stdin);
}
