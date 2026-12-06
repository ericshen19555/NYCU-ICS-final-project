#include "common.h"
#include "valuation.h"
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

size_t qty_from_str(char *qty_str) {
    // TODO: handle errors (FUCKING)
    char *endptr;
    errno = 0;
    return strtoull(qty_str, &endptr, 10);
}

Money price_from_str(char *price_str) {
    // TODO: handle errors (FUCKING)
    char *endptr;
    errno = 0;
    return (int)strtol(price_str, &endptr, 10);
}

void report(struct Map *prods) {
    // TODO
    (void)prods;
}
