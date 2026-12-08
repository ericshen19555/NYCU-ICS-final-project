#pragma once
#include "valuation.h"

struct Prod;
struct Cart;

struct Promo;
struct PromoCtx;

struct Promo *new_promo();
void free_promo(struct Promo *promo);
void free_promoctx(struct PromoCtx *ctx);
void promo_reset(struct Promo *promo);
void promo_set(struct Promo *promo, const struct Prod *trigger_prod, size_t min_qty, const struct Prod *target_prod, Percent price_pct);
struct PromoCtx *promo_get_ctx(const struct Promo *promo, const struct Cart *cart);
Percent promo_get_pct(const struct PromoCtx *ctx, const struct Prod *query_prod);

bool promo_save(const struct Promo *promo, FILE *fp);
