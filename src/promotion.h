#include "prod.h"
#include "valuation.h"

struct Promo;

struct Promo *new_promo();
void set_promo(struct Promo *promo, const struct Prod *trigger_item, size_t min_qty, const struct Prod *target_item, Percent price_pct);
Percent get_promo_pct(struct Promo *promo, const struct Prod *query_item);
