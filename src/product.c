#include "common.h"
#include "product.h"
#include "valuation.h"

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

void product_set_price(struct Product *product, Price price) {
    assert(product != NULL);
    product->price = price;
}
