#pragma once
#include "common.h"
#include "prod.h"

struct Promo;

struct Cart;

uint64_t cart_hash_cid(const void *cid);
bool cart_equal_cid(const void *cid1, const void *cid2);

const char *cart_id(const struct Cart *cart);
struct Cart *cart_from_id(const char *cid);
struct Cart *new_cart(const char *cid);
void free_cart(struct Cart *cart);
void free_cart_cb(void *cart);

struct Cart *find_cart(struct Map *carts, const char *cid);
bool cart_add(struct Cart *cart, const struct Prod *prod, size_t qty);
size_t cart_query_qty(const struct Cart *cart, const struct Prod *prod);
void cart_checkout(struct Cart *cart, struct Map *prods, struct Promo *promo);
