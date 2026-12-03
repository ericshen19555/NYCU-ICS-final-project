#include "common.h"
#include "prod.h"
#include "valuation.h"

#include <stdio.h>
#include "hash.h"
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

struct Prod *new_prod(char *pid, char *name) {
    
}

void free_prod(struct Prod *prod);  // TODO

void prod_set_price(struct Prod *prod, Price price) {
    assert(prod != NULL);
    prod->price = price;
    printf("OK PRICE %s %" PRIPrice "\n", prod->pid, price);
}

void prod_query(const struct Prod *prod);  // TODO
