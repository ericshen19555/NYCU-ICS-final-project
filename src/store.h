#pragma once

#include "promotion.h"
#include "data_struct/map.h"

struct Store;

struct Store *new_store();
void free_store(struct Store *store);

size_t *store_next_batch_id(const struct Store *store);
struct Promo *store_promo(const struct Store *store);
struct Map   *store_carts(const struct Store *store);
struct Map   *store_prods(const struct Store *store);

bool store_import(struct Store *store, FILE *fp);
bool store_save(const struct Store *store, FILE *fp);
bool store_load(struct Store *store, FILE *fp);
