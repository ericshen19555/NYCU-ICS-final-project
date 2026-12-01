#include "cart.h"
#include <stdio.h>

#define MAX_ID_LEN 16

struct Cart {
    char cid[MAX_ID_LEN];
};

char *cart_id(const struct Cart *cart) {
    return cart->cid;
}

struct Cart *new_cart(char *cid);  // TODO
void cart_add(struct Cart *cart, char *pid, size_t qty);  // TODO
void cart_checkout(struct Cart *cart);  // TODO
