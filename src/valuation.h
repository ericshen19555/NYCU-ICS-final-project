#pragma once
#include "data_struct/map.h"

typedef int Price;
typedef int Percent;
#define PRIPrice "d"

size_t qty_from_str(char *qty_str);
Price price_from_str(char *price_str);
void report(struct Map *prods);
