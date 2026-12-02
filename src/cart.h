#pragma once
#include "common.h"
#include "product.h"

struct Cart;

uint64_t cart_hash_cid(const void *cid);
bool cart_equal_cid(const void *cid1, const void *cid2);

char *cart_id(const struct Cart *cart);
struct Cart *new_cart(char *cid);
void free_cart(struct Cart *cart);
void cart_add(struct Cart *cart, const struct Product *product, size_t qty);
void cart_checkout(struct Cart *cart);
