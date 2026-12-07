#pragma once

#include <stdio.h>
#include "valuation.h"

struct Store;

struct Store *new_store();
void free_store(struct Store *store);

enum Result store_import(struct Store *store, FILE *fp, size_t *out_batch_count);
enum Result store_prod_price(struct Store *store, const char *pid, Money price);
enum Result store_update_promo(struct Store *store, const char *Aid, size_t N, const char *Bid, Percent P);
enum Result store_new_cart(struct Store *store, const char *cid);
enum Result store_cart_add(struct Store *store, const char *cid, const char *pid, size_t qty, size_t *out_qty);
enum Result store_cart_checkout(struct Store *store, const char *cid);
enum Result store_prod_query(struct Store *store, const char *pid);
enum Result store_report(struct Store *store);

enum Result store_save(const struct Store *store, FILE *fp);
enum Result store_load(struct Store *store, FILE *fp);
