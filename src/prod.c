#include "common.h"
#include "prod.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hash.h"
#include "utils.h"
#include "batch.h"
#include "valuation.h"
#include "data_struct/linked_list.h"
#include "data_struct/map.h"

#define MAX_ID_LEN   15
#define MAX_NAME_LEN 31
#define MAX_ID_SIZ   (MAX_ID_LEN + 1)
#define MAX_NAME_SIZ (MAX_NAME_LEN + 1)

struct Prod {
    char pid[MAX_ID_SIZ];
    char name[MAX_NAME_SIZ];
    Money price;  // -1: no price
    size_t stock;
    Money value;
    struct List *batches;  // List[Batch*]
};

uint64_t prod_hash_pid(const void *pid) {
    return hash_str(*(const char **)pid);
}

int prod_cmp_pid(const void *pid1, const void *pid2) {
    return strcmp(*(const char **)pid1, *(const char **)pid2);
}

bool prod_equal_pid(const void *pid1, const void *pid2) {
    return prod_cmp_pid(pid1, pid2) == 0;
}

const char *prod_id(const struct Prod *prod) {
    assert(prod != NULL);
    return prod->pid;
}

const char *prod_name(const struct Prod *prod) {
    assert(prod != NULL);
    return prod->name;
}

Money prod_price(const struct Prod *prod) {
    assert(prod != NULL);
    return prod->price;
}

size_t prod_stock(const struct Prod *prod) {
    assert(prod != NULL);
    return prod->stock;
}

size_t prod_batch_count(const struct Prod *prod) {
    assert(prod != NULL);
    return list_size(prod->batches);
}

Money prod_value(const struct Prod *prod) {
    assert(prod != NULL);
    return prod->value;
}

struct Prod *prod_from_id(const char *pid) {
    assert(pid != NULL);
    return container_of(pid, struct Prod, pid);
}

struct Prod *new_prod(const char *pid, const char *name) {
    assert(pid != NULL);
    assert(name != NULL);
    struct Prod *prod = malloc(sizeof(struct Prod));
    if (NULL_then_fuck(prod, FUCK_OOM)) return NULL;
    struct List *batches = new_list(sizeof(struct Batch *), free_batch_cb);
    if (NULL_then_fuck(batches, FUCK_OOM)) {
        free(prod);
        return NULL;
    }
    if (strlcpy_overflow_then_fuck(prod->pid,  pid,  sizeof(prod->pid))
     || strlcpy_overflow_then_fuck(prod->name, name, sizeof(prod->name))) {
        free_prod(prod);
        return NULL;
    }
    prod->price = -1;
    prod->stock = 0;
    prod->value = 0;
    prod->batches = batches;
    return prod;
}

void free_prod(struct Prod *prod) {
    if (prod == NULL) return;
    free_list(prod->batches);
    free(prod);
}

void free_prod_cb(void *prod) {
    free_prod(*(struct Prod **)prod);
}

struct Prod *find_prod(struct Map *prods, const char *pid) {
    struct MapEntry *entry = map_find(prods, &pid);
    if (entry == map_end(prods)) return NULL;
    return *(struct Prod **)map_entry_val(prods, entry);
}

static bool prod_check(const struct Prod *prod, size_t qty, bool erring) {
    if (prod->price == -1) {
        if (erring) ERRING(ERR_NO_PRICE);
        return false;
    }
    if (qty > prod->stock) {
        if (erring) ERRING_PID(ERR_INSUFFICIENT, prod_id(prod));
        return false;
    }
    return true;
}

bool prod_available(const struct Prod *prod, size_t qty) {
    return prod_check(prod, qty, 0);
}

bool prod_validate(const struct Prod *prod, size_t qty) {
    return prod_check(prod, qty, 1);
}

// Transfers ownership of `batch` to `prod` on success
enum Result prod_add_batch(struct Prod *prod, const struct Batch *batch) {
    assert(prod != NULL);
    assert(batch != NULL);
    if (NULL_then_fuck(list_push_back(prod->batches, &batch), FUCK_OOM)) return RES_FUCK;
    prod->stock += batch_qty(batch);
    prod->value += (Money)batch_qty(batch) * batch_cost(batch);
    return RES_OK;
}

Money prod_oldest_batch_cost(const struct Prod *prod) {
    assert(prod != NULL);
    if (prod->stock == 0) return -1;
    const struct Batch *batch = *(const struct Batch **)list_front(prod->batches);
    assert(batch_qty(batch) != 0);
    return batch_cost(batch);
}

Money prod_take_batch_qty(struct Prod *prod, size_t qty) {
    assert(prod_available(prod, qty));
    assert(qty != 0);
    prod->stock -= qty;
    Money cost = 0;
    while (qty) {
        struct Batch *batch = *(struct Batch **)list_front(prod->batches);
        size_t sub = batch_qty(batch);
        assert(sub);
        if (qty < sub) sub = qty;
        qty -= sub;
        prod->value -= (Money)sub * batch_cost(batch);
        cost += batch_take_qty(batch, sub);
        if (batch_qty(batch) == 0) {
            list_pop_front(prod->batches);
        }
    }
    return cost;
}

void prod_set_price(struct Prod *prod, Money price) {
    assert(prod != NULL);
    prod->price = price;
}

void prod_query(const struct Prod *prod) {
    assert(prod != NULL);
    if (prod->price == -1) {
        printf("QUERY %s %s price=none stock=%zu\n", prod_id(prod), prod_name(prod), prod->stock);
    } else {
        printf("QUERY %s %s price=%" PRIMoney " stock=%zu\n", prod_id(prod), prod_name(prod), prod->price, prod->stock);
    }
    if (prod->stock == 0) return;
    const struct ListNode *begin = list_begin(prod->batches);
    const struct ListNode *end = list_end(prod->batches);
    for (const struct ListNode *node = begin; node != end; node = list_node_next(node)) {
        const struct Batch *batch = *(const struct Batch **)list_node_data(node);
        printf("  #%zu qty=%zu cost=%d\n", batch_id(batch), batch_qty(batch), batch_cost(batch));
    }
}

bool prod_save_batch(const struct Prod *prod, FILE *fp) {
    assert(prod != NULL);
    assert(fp != NULL);
    const struct ListNode *begin = list_begin(prod->batches);
    const struct ListNode *end = list_end(prod->batches);
    for (const struct ListNode *node = begin; node != end; node = list_node_next(node)) {
        const struct Batch *batch = *(const struct Batch **)list_node_data(node);
        fprintf(fp, "%s %zu %zu %" PRIMoney "\n", prod_id(prod), batch_id(batch), batch_qty(batch), batch_cost(batch));
    }
    return ferror(fp) == 0;
}
