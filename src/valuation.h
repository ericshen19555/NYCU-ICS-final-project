#pragma once
#include <stddef.h>

typedef int Money;
typedef int Percent;
#define PRIMoney "d"
#define PRIPercent "d"

struct Valuation {
    Money revenue;
    Money cogs;
    Money gift_cost;
};

Money val_revenue(const struct Valuation *val);
Money val_cogs(const struct Valuation *val);
Money val_gift_cost(const struct Valuation *val);
Money val_profit(const struct Valuation *val);
void val_record(struct Valuation *val, Money total, Money cost, Money gift_cost);

size_t qty_from_str(const char *qty_str);
Money price_from_str(const char *price_str);
Money calc_subtotal(Money price, size_t qty, Percent pct);
