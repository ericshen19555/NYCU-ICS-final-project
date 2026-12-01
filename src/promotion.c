#include "common.h"
#include "valuation.h"

struct Promo {
    bool has_promo;
    const struct Product *trigger_item;
    size_t min_qty;
    const struct Product *target_item;
    Percent price_pct;
};
static struct Promo curr_promo = {  // TODO: support multi instance
    .has_promo = false
};

// command: PROMO <A> <N> <B> <P>
void set_promo(const struct Product *trigger_item, size_t min_qty, const struct Product *target_item, Percent price_pct) {
    // directly replaces the old one
    curr_promo = (struct Promo){
        .has_promo = true, 
        .trigger_item = trigger_item, 
        .min_qty = min_qty, 
        .target_item = target_item, 
        .price_pct = price_pct
    };
    puts("OK PROMO");
}

Percent get_promo_pct(const struct Product *query_item) {
    if (curr_promo.has_promo && product_eq(query_item, curr_promo.target_item)) {
        // TODO: check trigger item >= min qty
        // if (trigger item >= min qty) {
        //     return curr_promo.price_pct;
        // }
    }
    return (Percent)100;
}
