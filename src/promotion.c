#include "common.h"
#include "promotion.h"

#include "prod.h"
#include "cart.h"
#include "valuation.h"

struct Promo {
    bool has_promo;
    const struct Prod *trigger_item;
    size_t min_qty;
    const struct Prod *target_item;
    Percent price_pct;
};

struct PromoCtx {
    bool triggered;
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
    assert(promo != NULL);
    assert(trigger_item != NULL);
    assert(target_item != NULL);
    assert(trigger_item != target_item);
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

struct PromoCtx *promo_get_ctx(const struct Promo *promo, const struct Cart *cart) {
    assert(promo != NULL);
    assert(cart != NULL);
    struct PromoCtx *ctx = malloc(sizeof(struct PromoCtx));
    if (ctx == NULL) return NULL;
    size_t qty = cart_query_qty(cart, promo->trigger_item);
    ctx->triggered = qty >= promo->min_qty;
    return ctx;
}

Percent promo_get_pct(const struct Promo *promo, const struct PromoCtx *ctx, const struct Prod *query_item) {
    assert(promo != NULL);
    assert(ctx != NULL);
    assert(query_item != NULL);
    if (promo->has_promo && prod_eq(query_item, promo->target_item) && ctx->triggered) {
        return promo->price_pct;
    }
    return (Percent)100;
}
