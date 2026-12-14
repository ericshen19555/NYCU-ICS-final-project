#include "common.h"
#include "gift.h"

#include "prod.h"
#include "valuation.h"
#include "data_struct/vector.h"
#include "data_struct/heap.h"
#include <stdlib.h>

struct GiftCand {
    Money key;
    const struct Prod *prod;
};

static int giftcand_cmp(const void *cand1_void, const void *cand2_void) {
    const struct GiftCand *cand1 = cand1_void;
    const struct GiftCand *cand2 = cand2_void;
    if (cand1->key != cand2->key) {
        return (cand1->key > cand2->key) - (cand1->key < cand2->key);
    }
    const char *pid1 = prod_id(cand1->prod);
    const char *pid2 = prod_id(cand2->prod);
    return prod_cmp_pid(&pid1, &pid2);
}

static Money giftcand_calc_key(const struct Prod *prod) {
    const Money price = prod_price(prod);
    const Money cost  = prod_oldest_batch_cost(prod);
    assert(price != -1);
    assert(cost != -1);
    return price - cost;
}

static void init_giftcand(const struct Prod *prod, struct GiftCand *cand) {
    assert(prod != NULL);
    assert(cand != NULL);
    *cand = (struct GiftCand){
        .key = giftcand_calc_key(prod),
        .prod = prod
    };
}

struct Gift *new_gift(void) {
    struct Vector *vec = new_vector(sizeof(struct GiftCand), NULL);
    if (vec == NULL) return NULL;
    return (struct Gift *)vec;
}

void free_gift(struct Gift *gift) {
    if (gift == NULL) return;
    free_vector((struct Vector *)gift);
}

enum Result gift_update(struct Gift *gift, const struct Prod *prod) {
    assert(gift != NULL);
    assert(prod != NULL);
    if (!prod_available(prod, 1)) return RES_ERR;
    struct Vector *vec = (struct Vector *)gift;
    struct GiftCand *cand = vector_emplace_back(vec);
    if (NULL_then_fuck(cand, FUCK_OOM)) return RES_FUCK;
    init_giftcand(prod, cand);
    heappush(vector_data(vec), vector_size(vec), sizeof(struct GiftCand), giftcand_cmp);
    return RES_OK;
}

void gift_reset(struct Gift *gift) {
    assert(gift != NULL);
    struct Vector *vec = (struct Vector *)gift;
    vector_clear(vec);
}

static bool giftcand_isvalid(const struct GiftCand *cand) {
    assert(cand != NULL);
    const struct Prod *prod = cand->prod;
    return prod_available(prod, 1) && giftcand_calc_key(prod) == cand->key;
}

struct Prod *gift_take(struct Gift *gift) {
    assert(gift != NULL);
    struct Vector *vec = (struct Vector *)gift;
    while (!vector_empty(vec) && !giftcand_isvalid(vector_front(vec))) {
        heappop(vector_data(vec), vector_size(vec), sizeof(struct GiftCand), giftcand_cmp);
        vector_pop_back(vec);
    }
    if (vector_empty(vec)) return NULL;
    struct GiftCand *cand = vector_front(vec);
    return (struct Prod *)cand->prod;
}
