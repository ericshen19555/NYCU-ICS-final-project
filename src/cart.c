#include "common.h"
#include "cart.h"

#include "hash.h"
#include "prod.h"
#include "promotion.h"
#include "utils.h"
#include "data_struct/linked_list.h"
#include "data_struct/map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ID_LEN 15
#define MAX_ID_SIZ (MAX_ID_LEN + 1)

struct Cart {
    char cid[MAX_ID_SIZ];
    struct Map *prod_counter;  // Map[pid*, qty]
};

uint64_t cart_hash_cid(const void *cid) {
    return hash_str(*(const char **)cid);
}

bool cart_equal_cid(const void *cid1, const void *cid2) {
    return strcmp(*(const char **)cid1, *(const char **)cid2) == 0;
}

const char *cart_id(const struct Cart *cart) {
    assert(cart != NULL);
    return cart->cid;
}

struct Cart *cart_from_id(const char *cid) {
    assert(cid != NULL);
    return container_of(cid, struct Cart, cid);
}

struct Cart *new_cart(const char *cid) {
    assert(cid != NULL);
    struct Cart *cart = malloc(sizeof(struct Cart));
    if (NULL_then_fuck(cart, FUCK_OOM)) return NULL;
    struct Map *mp = new_map(sizeof(char *), sizeof(size_t), prod_hash_pid, prod_equal_pid, NULL, NULL);
    if (NULL_then_fuck(mp, FUCK_OOM)) {
        free_cart(cart);
        return NULL;
    }
    cart->prod_counter = mp;
    if (strlcpy_overflow_then_fuck(cart->cid, cid, sizeof(cart->cid))) {
        free_cart(cart);
        return NULL;
    }
    return cart;
}

void free_cart(struct Cart *cart) {
    if (cart == NULL) return;
    free_map(cart->prod_counter);
    free(cart);
}

void free_cart_cb(void *cart) {
    free_cart((struct Cart *)cart);
}

struct Cart *find_cart(struct Map *carts, const char *cid) {
    struct MapEntry *entry = map_find(carts, cid);
    if (entry == map_end(carts)) return NULL;
    return map_entry_val(carts, entry);
}

bool cart_add(struct Cart *cart, const struct Prod *prod, size_t qty) {
    assert(cart != NULL);
    assert(prod != NULL);
    assert(qty != 0);
    struct Map *mp = cart->prod_counter;
    struct MapEntry *entry = map_find(mp, prod_id(prod));
    if (entry == map_end(mp)) {
        size_t zero = 0;  // temporary, will be copied in map_insert
        if (NULL_then_fuck(map_insert(mp, prod_id(prod), &zero), FUCK_OOM)) return false;
    }
    *(size_t *)map_entry_val(mp, entry) += qty;
    return true;
}

size_t cart_query_qty(const struct Cart *cart, const struct Prod *prod) {
    assert(cart != NULL);
    assert(prod != NULL);
    struct Map *mp = cart->prod_counter;
    struct MapEntry *entry = map_find(mp, prod_id(prod));
    if (entry == map_end(mp)) return 0;
    return *(size_t *)map_entry_val(mp, entry);
}

static void hack_sort_map_list(const struct Map *mp) {
    // steal internal linked list
    struct MapHack {
        uint8_t _shift;  // for correct memory padding
        struct List *_lst;  // target
        // other members
    };
    struct List *lst = NULL;
    const uint8_t *base = (const uint8_t *)mp;
    memcpy(&lst, base + offsetof(struct MapHack, _lst), sizeof(struct List *));

    // after sorting the list, map indexing cannot be used
    list_sort(lst, prod_cmp_pid);
}

void cart_checkout(struct Cart *cart, struct Map *prods, struct Promo *promo) {
    struct PromoCtx *ctx = promo_get_ctx(promo, cart);
    struct Map *mp = cart->prod_counter;
    hack_sort_map_list(mp);

    // Check
    for (struct MapEntry *entry = map_begin(mp); entry != map_end(mp); entry = map_entry_next(mp, entry)) {
        char *pid = *(char **)map_entry_key(mp, entry);
        size_t qty = *(size_t *)map_entry_val(mp, entry);
        struct Prod *prod = prob_from_id(pid);
        if (!prod_available(prod, qty)) return;  // ERRING in prod
    }

    // Price
    Money total = 0;
    for (struct MapEntry *entry = map_begin(mp); entry != map_end(mp); entry = map_entry_next(mp, entry)) {
        char *pid = *(char **)map_entry_key(mp, entry);
        struct Prod *prod = prob_from_id(pid);
        size_t qty = *(size_t *)map_entry_val(mp, entry);
        Money subtotal = prod_subtotal(prod, ctx, qty);
        total += subtotal;
    }
    (void)total;

    // Take stock
    Money cost = 0;
    for (struct MapEntry *entry = map_begin(mp); entry != map_end(mp); entry = map_entry_next(mp, entry)) {
        char *pid = *(char **)map_entry_key(mp, entry);
        size_t qty = *(size_t *)map_entry_val(mp, entry);
        struct Prod *prod = prob_from_id(pid);
        cost += prod_take_batch_qty(prod, qty);
    }
    (void)cost;

    // TODO: Gifts   -> gift.h ?
    size_t expected_gift_count = total / 1000;
    (void)prods;

    // TODO:
    // Money profit = total - cost - gift_cost
    // Add TOTAL, COST and the gift cost to the accumulated revenue, cost of goods sold and gift cost. -> store.h ?
}
