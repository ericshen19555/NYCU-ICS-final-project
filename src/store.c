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
    struct Vector *gifts = new_vector(sizeof(struct Gift *), free_gift);
    if (store == NULL || promo == NULL || carts == NULL || prods == NULL || gifts == NULL) {
        free(store);
        free_promo(promo);
        free_map(carts);
        free_map(prods);
        free_gift(gifts);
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

size_t *store_next_batch_id(const struct Store *store) {
    assert(store != NULL);
    return (size_t *)(&store->next_batch_id);
}

struct Promo *store_promo(const struct Store *store) {
    assert(store != NULL);
    return store->promo;
}

struct Map *store_carts(const struct Store *store) {
    assert(store != NULL);
    return store->carts;
}

struct Map *store_prods(const struct Store *store) {
    assert(store != NULL);
    return store->prods;
}

struct Vecotr *store_gifts(const struct Store *store) {
    assert(store != NULL);
    return store->gifts;
}

enum Result store_import(struct Store *store, FILE *fp) {
    assert(store != NULL);
    assert(fp != NULL);
    struct Map *prods = store_prods(store);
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
        struct Batch *batch = new_batch(store_next_batch_id(store), qty, cost);
        if (NULL_then_fuck(batch, FUCK_OOM)) return RES_FUCK;
        enum Result res = prod_add_batch(prod, batch);
        if (res == RES_FUCK) {  // fucking OOM in prod_add_batch
            free_batch(batch);  // ownership transfer failed
            return RES_FUCK;
        }
        assert(res == RES_OK);
        ++batch_count;
    }
    printf("OK IMPORT %zu\n", batch_count);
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
