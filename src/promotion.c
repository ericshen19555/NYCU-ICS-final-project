#include "common.h"
#include "promotion.h"

#include "prod.h"
#include "valuation.h"

struct Promo {
    bool has_promo;
    const struct Prod *trigger_item;
    size_t min_qty;
    const struct Prod *target_item;
    Percent price_pct;
};

struct Promo *new_promo() {
    struct Promo *promo = malloc(sizeof(struct Promo));
    if (promo) return NULL;
    *promo = (struct Promo){
        .has_promo = true, 
        .trigger_item = NULL, 
        .min_qty = 0, 
        .target_item = NULL, 
        .price_pct = 0
    };
}

// command: PROMO <A> <N> <B> <P>
void promo_set(struct Promo *promo, const struct Prod *trigger_item, size_t min_qty, const struct Prod *target_item, Percent price_pct) {
    // directly replaces the old one
    *promo = (struct Promo){
        .has_promo = true, 
        .trigger_item = trigger_item, 
        .min_qty = min_qty, 
        .target_item = target_item, 
        .price_pct = price_pct
    };
    puts("OK PROMO");
}

Percent promo_get_pct(struct Promo *promo, const struct Prod *query_item) {
    if (promo->has_promo && prod_eq(query_item, promo->target_item)) {
        // TODO: check trigger item >= min qty
        // if (trigger item >= min qty) {
        //     return promo->price_pct;
        // }
    }
    return (Percent)100;
}
