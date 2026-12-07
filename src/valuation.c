#include "common.h"
#include "valuation.h"

#include <stdlib.h>
#include <errno.h>
#include <limits.h>

Money val_revenue(const struct Valuation *val) {
    assert(val != NULL);
    return val->revenue;
}
Money val_cogs(const struct Valuation *val) {
    assert(val != NULL);
    return val->cogs;
}
Money val_gift_cost(const struct Valuation *val) {
    assert(val != NULL);
    return val->gift_cost;
}

Money val_profit(const struct Valuation *val) {
    assert(val != NULL);
    return val->revenue - val->cogs - val->gift_cost;
}

void val_record(struct Valuation *val, Money total, Money cost, Money gift_cost) {
    assert(val != NULL);
    val->revenue   += total;
    val->cogs      += cost;
    val->gift_cost += gift_cost;
}

size_t qty_from_str(const char *qty_str) {
    // TODO: handle errors (FUCKING)
    char *endptr;
    errno = 0;
    return strtoull(qty_str, &endptr, 10);
}

Money price_from_str(const char *price_str) {
    // TODO: handle errors (FUCKING)
    char *endptr;
    errno = 0;
    return (int)strtol(price_str, &endptr, 10);
}

Money calc_subtotal(Money price, size_t qty, Percent pct) {
    return ((Money)price * (Money)qty * (Money)pct + 50) / 100;
}
