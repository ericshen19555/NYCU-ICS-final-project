#pragma once

struct Product;

uint64_t product_hash_pid(const void *pid);
bool product_equal_pid(const void *pid1, const void *pid2);

struct Product *new_product(char *pid, char *name);
void free_product(struct Product *product);
void product_set_price(struct Product *product, Price price);
void product_query(const struct Product *product);
