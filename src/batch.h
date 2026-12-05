#pragma once

struct Batch;

size_t batch_bid(const struct Batch *batch);
size_t batch_qty(const struct Batch *batch);
Price batch_cost(const struct Batch *batch);

struct Batch *new_batch(size_t *next_batch_id, size_t qty, Price cost);
void free_batch(struct Batch *batch);
