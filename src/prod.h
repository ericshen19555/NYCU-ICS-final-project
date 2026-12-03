#pragma once

struct Prod;

uint64_t prod_hash_pid(const void *pid);
bool prod_equal_pid(const void *pid1, const void *pid2);

struct Prod *new_prod(char *pid, char *name);
void free_prod(struct Prod *prod);
void prod_set_price(struct Prod *prod, Price price);
void prod_query(const struct Prod *prod);
