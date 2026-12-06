#pragma once
#include "valuation.h"

struct Batch;

size_t batch_bid(const struct Batch *batch);
size_t batch_qty(const struct Batch *batch);
Money batch_cost(const struct Batch *batch);

struct Batch *new_batch(size_t *next_batch_id, size_t qty, Money cost);
void free_batch(struct Batch *batch);
void free_batch_cb(void *batch);

Money batch_take_qty(struct Batch *batch, size_t qty);
