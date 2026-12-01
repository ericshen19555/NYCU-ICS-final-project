#include "common.h"
#include "valuation.h"

static size_t next_batch_id = 1;  // TODO: support multi instance

struct Batch {
    size_t bid;
    char *pid;
    char *name;
    size_t qty;
    Price cost;
};

void set_batch_id(size_t new_batch_id) {
    next_batch_id = new_batch_id;
}

size_t get_batch_id(void) {
    size_t batch_id = next_batch_id;
    ++next_batch_id;
    return batch_id;
}
