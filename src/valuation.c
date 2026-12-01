#include "common.h"
#include "valuation.h"
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

typedef int Price;

Price price_from_str(char *price_str) {
    // TODO: handle errors (FUCKING)
    char *endptr;
    errno = 0;
    return (int)strtol(price_str, &endptr, 10);
}
