#include "common.h"
#include "promotion.h"

#include <stdlib.h>
#include "prod.h"
#include "cart.h"
#include "utils.h"
#include "valuation.h"

struct Promo {
    bool has_promo;
    const struct Prod *trigger_prod;
    size_t min_qty;
    const struct Prod *target_prod;
    Percent price_pct;
};

struct PromoCtx {
    struct Promo *promo;
    bool triggered;
};

struct Promo *new_promo(void) {
    struct Promo *promo = malloc(sizeof(struct Promo));
    if (promo == NULL) return NULL;
    promo_reset(promo);
    return promo;
}

void free_promo(struct Promo *promo) {
    if (promo == NULL) return;
    free(promo);
}

void free_promoctx(struct PromoCtx *ctx) {
    if (ctx == NULL) return;
    free(ctx);
}

void promo_reset(struct Promo *promo) {
    *promo = (struct Promo){
        .has_promo = false, 
        .trigger_prod = NULL, 
        .min_qty = 0, 
        .target_prod = NULL, 
        .price_pct = 0
    };
}

// command: PROMO <A> <N> <B> <P>
void promo_set(struct Promo *promo, const struct Prod *trigger_prod, size_t min_qty, const struct Prod *target_prod, Percent price_pct) {
    assert(promo != NULL);
    assert(trigger_prod != NULL);
    assert(target_prod != NULL);
    assert(trigger_prod != target_prod);
    assert(1 <= price_pct && price_pct <= 99);
    // directly replaces the old one
    *promo = (struct Promo){
        .has_promo = true, 
        .trigger_prod = trigger_prod, 
        .min_qty = min_qty, 
        .target_prod = target_prod, 
        .price_pct = price_pct
    };
}

struct PromoCtx *promo_get_ctx(const struct Promo *promo, const struct Cart *cart) {
    assert(promo != NULL);
    assert(cart != NULL);
    struct PromoCtx *ctx = malloc(sizeof(struct PromoCtx));
    if (ctx == NULL) return NULL;
    ctx->promo = (struct Promo *)promo;
    if (promo->has_promo) {
        size_t qty = cart_query_qty(cart, prod_id(promo->trigger_prod));
        ctx->triggered = qty >= promo->min_qty;
    } else {
        ctx->triggered = false;
    }
    return ctx;
}

Percent promo_get_pct(const struct PromoCtx *ctx, const struct Prod *query_prod) {
    assert(ctx != NULL);
    assert(query_prod != NULL);
    const struct Promo *promo = ctx->promo;
    if (promo->has_promo) {
        const char *query_pid  = prod_id(query_prod);
        const char *target_pid = prod_id(promo->target_prod);
        if (prod_equal_pid(&query_pid, &target_pid) && ctx->triggered) {
            return promo->price_pct;
        }
    }
    return (Percent)100;
}

bool promo_save(const struct Promo *promo, FILE *fp) {
    assert(promo != NULL);
    assert(fp != NULL);
    fprintf(fp, "PROMO %d\n", promo->has_promo);
    if (promo->has_promo) {
        fprintf(fp, "%s %zu %s %" PRIPercent "\n", prod_id(promo->trigger_prod), promo->min_qty, prod_id(promo->target_prod), promo->price_pct);
    }
    return ferror(fp) == 0;
}
