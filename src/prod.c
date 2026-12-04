#include "common.h"
#include "prod.h"

#include <stdio.h>
#include "hash.h"
#include "utils.h"
#include "batch.h"
#include "valuation.h"
#include "data_struct/linked_list.h"

#define MAX_ID_LEN   15
#define MAX_NAME_LEN 31
#define MAX_ID_SIZ   (MAX_ID_LEN + 1)
#define MAX_NAME_SIZ (MAX_NAME_LEN + 1)

struct Prod {
    char pid[MAX_ID_SIZ];
    char name[MAX_NAME_SIZ];
    Price price;  // -1: no price
    size_t stock;
    struct List *batches;  // List[Batch*]
};

uint64_t prod_hash_pid(const void *pid) {
    return hash_str(*(const char **)pid);
}

bool prod_equal_pid(const void *pid1, const void *pid2) {
    return strcmp(*(const char **)pid1, *(const char **)pid2) == 0;
}

const char *prod_id(const struct Prod *prod) {
    return prod->pid;
}

const char *prod_name(const struct Prod *prod) {
    return prod->name;
}

struct Prod *prob_from_id(const char *pid) {
    assert(pid != NULL);
    return container_of(pid, struct Prod, pid);
}

struct Prod *new_prod(const char *pid, const char *name) {
    assert(pid != NULL);
    assert(name != NULL);
    struct Prod *prod = malloc(sizeof(struct Prod));
    if (NULL_then_fuck(prod, FUCK_OOM)) return NULL;
    struct List *lst = new_list(sizeof(struct Batch *), NULL);  // TOOD: batch free function ?
    if (NULL_then_fuck(lst, FUCK_OOM)) return NULL;
    if (strlcpy_overflow_then_fuck(prod->pid,  pid,  sizeof(prod->pid))
     || strlcpy_overflow_then_fuck(prod->name, name, sizeof(prod->name))) {
        free_prod(prod);
        return NULL;
    }
    prod->price = -1;
    prod->stock = 0;
    return prod;
}

void free_prod(struct Prod *prod) {
    if (prod == NULL) return;
    free_list(prod->batches);
    free(prod);
}

struct Prod *find_prod(struct Map *prods, char *pid) {
    struct MapEntry *entry = map_find(prods, pid);
    if (entry == map_end(prods)) return NULL;
    return map_entry_val(prods, entry);
}

// TODO: new batch ?

void prod_set_price(struct Prod *prod, Price price) {
    assert(prod != NULL);
    prod->price = price;
    printf("OK PRICE %s %" PRIPrice "\n", prod->pid, price);
}

void prod_query(const struct Prod *prod);  // TODO
