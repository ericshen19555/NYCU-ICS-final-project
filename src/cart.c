#include "cart.h"
#include <stdio.h>

struct Cart;

struct Cart *new_cart(char *cid);
void cart_add(struct Cart *cart, char *pid, size_t qty);
void cart_checkout(struct Cart *cart);
