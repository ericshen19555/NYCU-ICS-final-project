#pragma once
#include <stddef.h>

typedef int Money;
typedef int Percent;
#define PRIMoney "d"
#define PRIPercent "d"

size_t qty_from_str(const char *qty_str);
Money price_from_str(const char *price_str);
Money calc_subtotal(Money price, size_t qty, Percent pct);
