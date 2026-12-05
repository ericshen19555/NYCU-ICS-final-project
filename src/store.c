#include "common.h"
#include "store.h"

#include "cart.h"
#include "prod.h"
#include "promotion.h"
#include "data_struct/map.h"

struct Store {
    struct Promo *promo;
    struct Map *carts;  // Map[cid*, cart*]
    struct Map *prods;  // Map[pid*, prod*]
};

struct Store *new_store() {
    struct Store *store = malloc(sizeof(struct Store));
    struct Promo *promo = new_promo();
    struct Map *carts = new_map(sizeof(char *), sizeof(struct Cart *), cart_hash_cid, cart_equal_cid, NULL, free_cart);
    struct Map *prods = new_map(sizeof(char *), sizeof(struct Prod *), prod_hash_pid, prod_equal_pid, NULL, free_prod);
    if (store == NULL || promo == NULL || carts == NULL || prods == NULL) {
        free(store);
        free_promo(promo);
        free_map(carts);
        free_map(prods);
        return NULL;
    }
    *store = (struct Store){
        .promo = promo,
        .carts = carts,
        .prods = prods,
    };
    return store;
}

void free_store(struct Store *store) {
    if (store == NULL) return;
    free_promo(store->promo);
    free_map(store->carts);
    free_map(store->prods);
    free(store);
}

struct Promo *store_promo(const struct Store *store) {
    assert(store != NULL);
    return store->promo;
}

struct Map   *store_carts(const struct Store *store) {
    assert(store != NULL);
    return store->carts;
}

struct Map   *store_prods(const struct Store *store) {
    assert(store != NULL);
    return store->prods;
}

bool store_save(const struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    // TODO
    puts("OK SAVE");
    return true;
}

bool store_load(struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    // TODO
    puts("OK LOAD");
    return true;
}
