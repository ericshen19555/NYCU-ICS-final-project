#include "global.h"
#define MAX_LINE_LEN 129

#define PARSE_ARG(x) \
    char *x = strtok_r(NULL, SPACES, &tok_state); \
    if (NULL_then_fuck(x, FUCK_INPUT_ARGUMENT)) return FUCK;

typedef enum {
    OK, FUCK, QUIT
} Result;

char input_line[MAX_LINE_LEN];
const char SPACES[] = " \t\n\v\f\r";

bool NULL_then_fuck(const void *ptr, const char *FUCK_msg) {
    if (ptr == NULL) {
        if (FUCK_msg) FUCKING(FUCK_msg);
        return true;
    }
    return false;
}

Result commands_handler() {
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
            // TODO: IMPORT
            printf("OK IMPORT ");
            break;
        }
        case CMD_PRICE: {
            PARSE_ARG(pid); PARSE_ARG(price);
            // TODO: PRICE
            printf("OK PRICE");
            break;
        }
        case CMD_PROMO: {
            PARSE_ARG(A); PARSE_ARG(N); PARSE_ARG(B); PARSE_ARG(P);
            // TODO: PROMO
            puts("OK PROMO");
            break;
        }
        case CMD_CART: {
            PARSE_ARG(cid);
            // TODO: CART
            puts("OK CART");
            break;
        }
        case CMD_ADD: {
            PARSE_ARG(cid); PARSE_ARG(pid); PARSE_ARG(qty);
            // TODO: ADD
            break;
        }
        case CMD_CHECKOUT: {
            PARSE_ARG(cid);
            // TODO: CHECKOUT
            break;
        }
        case CMD_QUERY: {
            PARSE_ARG(qid);
            // TODO: QUERY
            break;
        }
        case CMD_REPORT: {
            // TODO: REPORT
            break;
        }
        case CMD_SAVE: {
            char *file = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: SAVE
            puts("OK SAVE");
            break;
        }
        case CMD_LOAD: {
            char *file = tok_state; tok_state = NULL;
            if (NULL_then_fuck(file, FUCK_INPUT_ARGUMENT)) return FUCK;
            // TODO: LOAD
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

int main(void) {
    while (true) {
        Result res = commands_handler();
        if (res == FUCK || res == QUIT) break;
    }
    return 0;
}