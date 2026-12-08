#pragma once
#include "batch.h"
#include "valuation.h"

struct Prod;
struct Map;  // data_struct/map.h

uint64_t prod_hash_pid(const void *pid);
int prod_cmp_pid(const void *pid1, const void *pid2);
bool prod_equal_pid(const void *pid1, const void *pid2);

const char *prod_id(const struct Prod *prod);
const char *prod_name(const struct Prod *prod);
Money prod_price(const struct Prod *prod);
size_t prod_stock(const struct Prod *prod);
size_t prod_batch_count(const struct Prod *prod);
Money prod_value(const struct Prod *prod);

struct Prod *prod_from_id(const char *pid);
struct Prod *new_prod(const char *pid, const char *name);
void free_prod(struct Prod *prod);
void free_prod_cb(void *prod);

struct Prod *find_prod(struct Map *prods, const char *pid);
bool prod_available(const struct Prod *prod, size_t qty);
bool prod_validate(const struct Prod *prod, size_t qty);
enum Result prod_add_batch(struct Prod *prod, const struct Batch *batch);  // Transfers ownership of `batch` to `prod` on success
Money prod_oldest_batch_cost(const struct Prod *prod);
Money prod_take_batch_qty(struct Prod *prod, size_t qty);

void prod_set_price(struct Prod *prod, Money price);
void prod_query(const struct Prod *prod);

bool prod_save_batch(const struct Prod *prod, FILE *fp);
