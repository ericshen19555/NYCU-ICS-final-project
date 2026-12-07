#include "common.h"
#include "store.h"

#include <string.h>
#include <stdlib.h>
#include "cart.h"
#include "prod.h"
#include "gift.h"
#include "batch.h"
#include "promotion.h"
#include "data_struct/map.h"
#include "data_struct/vector.h"

#define MAX_LINE_LEN 128
#define MAX_LINE_SIZ (MAX_LINE_LEN + 2)

char file_line[MAX_LINE_SIZ];

struct Store {
    size_t next_batch_id;
    struct Promo  *promo;
    struct Map    *carts;  // Map[cid*, cart*]
    struct Map    *prods;  // Map[pid*, prod*]
    struct Vector *gifts;  // Vector -> Heap
};

struct Store *new_store() {
    struct Store  *store = malloc(sizeof(struct Store));
    struct Promo  *promo = new_promo();
    struct Map    *carts = new_map(sizeof(char *), sizeof(struct Cart *), cart_hash_cid, cart_equal_cid, NULL, free_cart_cb);
    struct Map    *prods = new_map(sizeof(char *), sizeof(struct Prod *), prod_hash_pid, prod_equal_pid, NULL, free_prod_cb);
    struct Vector *gifts = new_vector(sizeof(struct Gift *), free_gift_cb);
    if (store == NULL || promo == NULL || carts == NULL || prods == NULL || gifts == NULL) {
        free(store);
        free_promo(promo);
        free_map(carts);
        free_map(prods);
        free_vector(gifts);
        return NULL;
    }
    *store = (struct Store){
        .next_batch_id = 1,
        .promo = promo,
        .carts = carts,
        .prods = prods,
        .gifts = gifts
    };
    return store;
}

void free_store(struct Store *store) {
    if (store == NULL) return;
    free_promo(store->promo);
    free_map(store->carts);
    free_map(store->prods);
    free_vector(store->gifts);
    free(store);
}

enum Result store_import(struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    struct Map *prods = store->prods;
    size_t batch_count = 0;
    while (fgets(file_line, MAX_LINE_SIZ, stdin) != NULL) {
        size_t len = strcspn(file_line, "\n");
        file_line[len] = '\0';
        if (len == 0) {
            FUCKING(FUCK_EMPTY_STOCK_LINE);
            return RES_FUCK;
        }
        char *sep = NULL;
        char *pid = file_line;
        if (NULL_then_fuck(sep = strstr(pid, "###"), FUCK_NO_DELIM)) return RES_FUCK;
        char *name = sep + 3;
        if (NULL_then_fuck(sep = strstr(name, "@@@"), FUCK_NO_DELIM)) return RES_FUCK;
        char *qty_str = sep + 3;
        if (NULL_then_fuck(sep = strstr(qty_str, "&&&"), FUCK_NO_DELIM)) return RES_FUCK;
        char *cost_str = sep + 3;

        struct Prod *prod = find_prod(prods, pid);
        if (prod == NULL) {
            prod = new_prod(pid, name);
            if (NULL_then_fuck(prod, FUCK_OOM)) return RES_FUCK;
            if (NULL_then_fuck(map_insert(prods, prod_id(prod), prod), FUCK_OOM)) {
                free_prod(prod);
                return RES_FUCK;
            }
        }
        size_t qty = qty_from_str(qty_str);
        if (qty == 0) {
            FUCKING(FUCK_ZERO_QTY);
            return RES_FUCK;
        }
        Money cost = price_from_str(cost_str);
        struct Batch *batch = new_batch(&store->next_batch_id, qty, cost);
        if (NULL_then_fuck(batch, FUCK_OOM)) return RES_FUCK;
        enum Result prod_res = prod_add_batch(prod, batch);
        if (prod_res == RES_FUCK) {  // fucking OOM in prod_add_batch
            free_batch(batch);  // ownership transfer failed
            return RES_FUCK;
        }
        assert(prod_res == RES_OK);
        ++batch_count;
    }
    printf("OK IMPORT %zu\n", batch_count);
    return RES_OK;
}

enum Result store_prod_price(struct Store *store, const char *pid, Money price) {
    assert(store != NULL);
    assert(pid != NULL);
    struct Prod *prod = find_prod(store->prods, pid);
    if (NULL_then_err(prod, ERR_NO_PROD)) return RES_ERR;
    prod_set_price(prod, price);
    return RES_OK;
}

enum Result store_update_promo(struct Store *store, const char *Aid, size_t N, const char *Bid, Percent P) {
    assert(store != NULL);
    assert(Aid != NULL);
    assert(Bid != NULL);
    if (prod_equal_pid(Aid, Bid)) {
        FUCKING(FUCK_PROMO_SAME_PROD);
        return RES_FUCK;
    }
    struct Prod *A = find_prod(store->prods, Aid);
    struct Prod *B = find_prod(store->prods, Bid);
    if (NULL_then_fuck(A, FUCK_PROMO_NO_PROD)) return RES_FUCK;
    if (NULL_then_fuck(B, FUCK_PROMO_NO_PROD)) return RES_FUCK;
    promo_set(store->promo, A, N, B, P);
    return RES_OK;
}

enum Result store_new_cart(struct Store *store, const char *cid) {
    assert(store != NULL);
    assert(cid != NULL);
    struct Cart *cart = new_cart(cid);
    if (cart == NULL) return RES_FUCK;  // fucking in new_cart
    struct MapEntry *cart_entry = map_assign(store->carts, cart_id(cart), cart);
    if (NULL_then_fuck(cart_entry, FUCK_OOM)) {
        free_cart(cart);
        return RES_FUCK;
    }
    return RES_OK;
}

enum Result store_cart_add(struct Store *store, const char *cid, const char *pid, size_t qty) {
    assert(store != NULL);
    assert(cid != NULL);
    assert(pid != NULL);
    assert(qty != 0);
    struct Cart *cart = find_cart(store->carts, cid);
    if (NULL_then_err(cart, ERR_NO_CART)) return RES_ERR;
    struct Prod *prod = find_prod(store->prods, pid);
    if (NULL_then_err(prod, ERR_NO_PROD)) return RES_ERR;
    if (!cart_add(cart, prod, qty)) return RES_FUCK;  // fucking OOM in cart_add
    return RES_OK;
}

enum Result store_cart_checkout(struct Store *store, const char *cid) {
    assert(store != NULL);
    assert(cid != NULL);
    struct Cart *cart = find_cart(store->carts, cid);
    if (NULL_then_err(cart, ERR_NO_CART)) return RES_ERR;
    cart_checkout(cart, store->prods, store->promo);
    map_erase(store->carts, cid);  // close (free) the cart
    return RES_OK;
}

enum Result store_prod_query(struct Store *store, const char *pid) {
    assert(store != NULL);
    assert(pid != NULL);
    struct Prod *prod = find_prod(store->prods, pid);
    if (NULL_then_err(prod, ERR_NO_PROD)) return RES_ERR;
    prod_query(prod);
    return RES_OK;
}

enum Result store_report(struct Store *store) {
    assert(store != NULL);
    report(store->prods);
    return RES_OK;
}

enum Result store_save(const struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    // TODO
    puts("OK SAVE");
    return RES_OK;
}

enum Result store_load(struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    // TODO
    puts("OK LOAD");
    return RES_OK;
}
