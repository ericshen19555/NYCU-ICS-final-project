#pragma once
#define _GNU_SOURCE
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "errors.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data_struct/linked_list.h"
#include "data_struct/map.h"

#define MAX_ID_LEN 16
#define MAX_NAME_LEN 32

typedef int Price;
typedef int Percent;  // [0, 100]
struct Product {
    char *id;
    char *name;
    Price price;  // -1: no price
    size_t stock;
    // batches: may be linked lists
};
struct Cart {
    char *id;
};

void set_batch_id(size_t new_batch_id);
size_t get_batch_id(void);

struct Product *product_from_str(char *s);
bool product_eq(const struct Product *a, const struct Product *b);

struct Cart *cart_from_str(char *s);

void set_promo(const struct Product *trigger_item, size_t min_qty, const struct Product *target_item, Percent price_pct);
Percent get_promo_pct(const struct Product *query_item);
