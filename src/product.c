#include "common.h"
#include "product.h"
#include "valuation.h"

#include <stdio.h>
#include "hash.h"
#include "data_struct/linked_list.h"

#define MAX_ID_LEN 16
#define MAX_NAME_LEN 32

struct Product {
    char pid[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
    Price price;  // -1: no price
    size_t stock;
    struct List *batches;  // List[Batch*]
};

uint64_t product_hash_pid(const void *pid) {
    return hash_str(*(const char **)pid);
}

bool product_equal_pid(const void *pid1, const void *pid2) {
    return strcmp(*(const char **)pid1, *(const char **)pid2) == 0;
}

struct Product *new_product(char *pid, char *name);  // TODO
void free_product(struct Product *product);  // TODO

void product_set_price(struct Product *product, Price price) {
    assert(product != NULL);
    product->price = price;
}

void product_query(const struct Product *product);  // TODO
