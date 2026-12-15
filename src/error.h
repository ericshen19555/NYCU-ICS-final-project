#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <assert.h>

#include <stdio.h>

// unexpected errors = fucked up
#define FUCK_PREFIX             "[FUCKED UP] "
#define FUCK_READING_LINE       "fucked when reading a line."
#define FUCK_INPUT_LINE         "the input line was fucked."
#define FUCK_INPUT_COMMAND      "the input command was fucked."
#define FUCK_INPUT_ARGUMENT     "the input argument was fucked."
#define FUCK_FILE               "fucked when fucking a file."
#define FUCK_OOM                "fucked while panhandling for spare bytes"
#define FUCK_EXISTING_PID       "tried to get fucked as a new prod with existing pid during LOADing, who is that DOROBOU NEKO!!"
#define FUCK_EXISTING_CID       "tried to fuck a new cart with existing cid, no no no i'm refusing to be the side piece"
#define FUCK_PROMO_SAME_PROD    "fucked the same products during promotion"
#define FUCK_PROMO_NO_PROD      "can't find the product to fuck during promotion"
#define FUCK_TOO_LONG           "oh fuck yours is too long (pid/cid/name)"
#define FUCK_EMPTY_STOCK_LINE   "read a lonely stock line with no chars' company in the dead of night :pensive:"
#define FUCK_NO_DELIM           "found no delimiter in the stock line to split my longing for you :broken_heart:"
#define FUCK_ZERO_QTY           "got 0 qty, just like your warmth for me :wilted_rose:"
#define FUCK_LOAD_BATCH_NO_PROD "during LOADing our memories, you yakusokued to give this prod in PRODUCTS lines but you didn't, I cannot gaman you anymore!"

#define FUCKING(msg) \
    fprintf(stderr, FUCK_PREFIX "%s (at %s:%d)\n", msg, __FILE_NAME__, __LINE__)

#define NULL_then_fuck(ptr, msg) \
    ((ptr) == NULL ? (((msg) ? FUCKING(msg) : (void)0), true) : false)

// expected errors
#define ERR_PREFIX          "ERR "
#define ERR_NO_PROD         "NO_PRODUCT"
#define ERR_NO_CART         "NO_CART"
#define ERR_NO_PRICE        "NO_PRICE"
#define ERR_INSUFFICIENT    "INSUFFICIENT"
#define ERR_FILE_OPEN       "FILE_OPEN"

#define ERRING(msg) \
    fprintf(stdout, ERR_PREFIX "%s\n", msg)

#define ERRING_PID(msg, pid) \
    fprintf(stdout, ERR_PREFIX "%s %s\n", msg, pid)

enum Result {
    RES_OK,
    RES_ERR,
    RES_FUCK
};

__attribute__((access(none, 1)))
bool NULL_then_err (const void *ptr, const char *ERR_msg);
