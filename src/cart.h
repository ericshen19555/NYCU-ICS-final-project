#pragma once
#include "common.h"
#include "valuation.h"

struct Cart;
struct Map;  // data_struct/map.h

typedef uint64_t (*CartKeyHashFn)(const void *key);
typedef bool (*CartKeyEqualFn)(const void *key1, const void *key2);
typedef int (*CartKeyCmpFn)(const void *key1, const void *key2);
typedef bool (*CartItFn)(const char *pid, size_t qty, void *ctx);

uint64_t cart_hash_cid(const void *cid);
bool cart_equal_cid(const void *cid1, const void *cid2);

const char *cart_id(const struct Cart *cart);
struct Cart *cart_from_id(const char *cid);
struct Cart *new_cart(const char *cid, CartKeyHashFn hash_fn, CartKeyEqualFn equal_fn);
void free_cart(struct Cart *cart);
void free_cart_cb(void *cart);

struct Cart *find_cart(struct Map *carts, const char *cid);
bool cart_add(struct Cart *cart, const char *pid, size_t qty, size_t *out_qty);
size_t cart_query_qty(const struct Cart *cart, const char *pid);

void cart_sort_entries(struct Cart *cart, CartKeyCmpFn);
bool cart_foreach(const struct Cart *cart, CartItFn fn, void *ctx);
