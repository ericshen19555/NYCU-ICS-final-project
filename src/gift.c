#include "common.h"
#include "gift.h"

#include "valuation.h"
#include <stdlib.h>

struct Prod;  // prod.h

struct Gift {
    Money price_sub_unit_cost;
    struct Prod *prod;
};

struct Gift *new_gift() {
    struct Gift *gift = malloc(sizeof(struct Gift));
    if (gift == NULL) return NULL;
    // TODO: init
    return gift;
}

void free_gift(struct Gift *gift) {
    if (gift == NULL) return;
    free(gift);
}

void free_gift_cb(void *gift) {
    free_gift(gift);
}
