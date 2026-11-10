#include "global.h"
#define MAX_LINE_LEN 129

typedef enum {
    OK, ERR, QUIT
} Result;

char input_line[MAX_LINE_LEN];
const char SPACES[] = " \t\n\v\f\r";

bool NULL_then_fuck(const void *ptr, const char *ERR_msg) {
    if (ptr == NULL) {
        if (ERR_msg) fputs(stderr, ERR_msg);
        return 1;
    }
    return 0;
}

Result commands_handler() {
    if (NULL_then_fuck(fgets(input_line, MAX_LINE_LEN, stdin), ERR_READING_LINE)) return ERR;
    char *tok_state = NULL;
    char *command = strtok_r(input_line, SPACES, &tok_state);
    if (NULL_then_fuck(command, ERR_INPUTED_LINE)) return ERR;
    struct Command *res = lookup_command(command, strlen(command));
    if (NULL_then_fuck(res, ERR_INPUTED_LINE)) return ERR;
    switch (res->id) {
        case CMD_IMPORT:
            break;
        case CMD_PRICE:
            break;
        case CMD_PROMO:
            break;
        case CMD_CART:
            break;
        case CMD_ADD:
            break;
        case CMD_CHECKOUT:
            break;
        case CMD_QUERY:
            break;
        case CMD_REPORT:
            break;
        case CMD_SAVE:
            break;
        case CMD_LOAD:
            break;
        case CMD_QUIT:
            return QUIT;
        default:
            fprintf(stderr, ERR_COMMAND);
            return ERR;
    }
    return OK;
}

int main(void) {
    while (1) {
        Result res = commands_handler();
        if (res == ERR || res == QUIT) break;
    }
    return 0;
}