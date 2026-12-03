#include "common.h"
#include "cart.h"
#include "hash.h"
#include <stdio.h>
#include <string.h>

#define MAX_ID_LEN 15
#define MAX_ID_SIZ (MAX_ID_LEN + 1)

struct Cart {
    char cid[MAX_ID_SIZ];
};

uint64_t cart_hash_cid(const void *cid) {
    return hash_str(*(const char **)cid);
}

bool cart_equal_cid(const void *cid1, const void *cid2) {
    return strcmp(*(const char **)cid1, *(const char **)cid2) == 0;
}

char *cart_id(const struct Cart *cart) {
    return cart->cid;
}

struct Cart *new_cart(char *cid);  // TODO
void free_cart(struct Cart *cart);  // TODO
void cart_add(struct Cart *cart, const struct Prod *prod, size_t qty);  // TODO
void cart_checkout(struct Cart *cart);  // TODO
