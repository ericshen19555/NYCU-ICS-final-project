#pragma once
#include "common.h"

struct Cart;

char *cart_id(const struct Cart *cart);
struct Cart *new_cart(char *cid);
void cart_add(struct Cart *cart, char *pid, size_t qty);
void cart_checkout(struct Cart *cart);
