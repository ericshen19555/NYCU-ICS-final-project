#pragma once
#include "data_struct/map.h"

typedef int Money;
typedef int Percent;
#define PRIMoney "d"
#define PRIPercent "d"

size_t qty_from_str(char *qty_str);
Money price_from_str(char *price_str);
void report(struct Map *prods);
