#include <criterion/criterion.h>
#include <stdio.h>
#include <stdlib.h>

#include "batch.h"
#include "cart.h"
#include "error.h"
#include "fail_alloc.h"
#include "gift.h"
#include "prod.h"
#include "promotion.h"
#include "store.h"
#include "data_struct/linked_list.h"
#include "data_struct/map.h"
#include "data_struct/vector.h"

static uint64_t hash_key(const void *key) { return (uint64_t)*(const int *)key; }
static bool equal_key(const void *a, const void *b) { return *(const int *)a == *(const int *)b; }
static uint64_t hash_empty_key(const void *key) { (void)key; return 0; }
static bool equal_empty_key(const void *a, const void *b) { (void)a; (void)b; return true; }

static bool stop_cart_visit(const char *pid, size_t qty, void *ctx) {
    (void)pid;
    (void)qty;
    (void)ctx;
    return false;
}

Test(edge_branches, vector_allocation_failures_and_null_cleanup) {
    struct Vector *v = new_vector(sizeof(int), NULL);
    cr_assert_not_null(v);
    fail_alloc_after(1);
    cr_assert_not(vector_resize(v, 1));
    fail_alloc_disable();
    int value = 7;
    fail_alloc_after(1);
    cr_assert_not(vector_assign(v, 100, &value));
    fail_alloc_disable();
    fail_alloc_after(1);
    cr_assert_null(vector_insert(v, vector_end(v), &value));
    fail_alloc_disable();
    free_vector(v);
    free_vector(NULL);
}

Test(edge_branches, map_resize_oom_empty_clear_and_null_error_message) {
    struct Map *mp = new_map(sizeof(int), sizeof(int), hash_key, equal_key, NULL, NULL);
    cr_assert_not_null(mp);
    fail_alloc_after(1);
    cr_assert_not(map_reserve(mp, 8));
    fail_alloc_disable();
    fail_alloc_after(2);
    cr_assert_not(map_reserve(mp, 8));
    fail_alloc_disable();
    cr_assert(map_empty(mp));
    map_clear(mp);
    int k = 1, v = 2;
    cr_assert_not_null(map_insert(mp, &k, &v));
    map_clear(mp);
    free_map(mp);
    cr_assert(NULL_then_err(NULL, NULL));
    cr_assert_not(NULL_then_err(&k, NULL));
    struct Map *set = new_map(0, 0, hash_empty_key, equal_empty_key, NULL, NULL);
    cr_assert_not_null(set);
    int one = 1;
    cr_assert_not_null(map_insert(set, NULL, NULL));
    cr_assert(map_contains(set, &one));
    free_map(set);
}

Test(edge_branches, list_cart_and_product_allocation_failure_callbacks) {
    struct List *lst = new_list(sizeof(int), NULL);
    cr_assert_not_null(lst);
    int x = 1;
    fail_alloc_after(1);
    cr_assert_null(list_push_back(lst, &x));
    fail_alloc_disable();
    free_list(lst);

    struct Cart *cart = new_cart("C", prod_hash_pid, prod_equal_pid);
    cr_assert_not_null(cart);
    fail_alloc_after(1);
    cr_assert_not(cart_add(cart, "P", 1, NULL));
    fail_alloc_disable();
    cr_assert(cart_add(cart, "P", 1, NULL));
    cr_assert_not(cart_foreach(cart, stop_cart_visit, NULL));
    free_cart(cart);

    size_t next = 1;
    struct Prod *prod = new_prod("P", "Product");
    cr_assert_not_null(prod);
    struct Batch *batch = new_batch(&next, 1, 2);
    cr_assert_not_null(batch);
    fail_alloc_after(1);
    cr_assert_eq(prod_add_batch(prod, batch), RES_FUCK);
    fail_alloc_disable();
    cr_assert_eq(prod_stock(prod), 0);
    cr_assert_eq(prod_value(prod), 0);
    cr_assert_eq(prod_oldest_batch_cost(prod), -1);
    free_batch(batch);
    free_prod(prod);
    free_prod(NULL);
    struct Prod *null_prod = NULL;
    free_prod_cb(&null_prod);
    struct Batch *null_batch = NULL;
    free_batch_cb(&null_batch);
    struct Cart *null_cart = NULL;
    free_cart_cb(&null_cart);
}

Test(edge_branches, promo_context_and_persistence_combinations) {
    size_t next = 1;
    struct Prod *a = new_prod("A", "Trigger");
    struct Prod *b = new_prod("B", "Target");
    struct Prod *c = new_prod("C", "Other");
    cr_assert_not_null(a);
    cr_assert_not_null(b);
    cr_assert_not_null(c);
    struct Batch *ba = new_batch(&next, 2, 1);
    struct Batch *bb = new_batch(&next, 2, 2);
    cr_assert_eq(prod_add_batch(a, ba), RES_OK);
    cr_assert_eq(prod_add_batch(b, bb), RES_OK);
    prod_set_price(a, 10);
    prod_set_price(b, 20);
    prod_set_price(c, 30);
    struct Cart *cart = new_cart("CART", prod_hash_pid, prod_equal_pid);
    cr_assert_not_null(cart);
    cr_assert(cart_add(cart, "A", 1, NULL));
    struct Promo *promo = new_promo();
    cr_assert_not_null(promo);
    struct PromoCtx *ctx = promo_get_ctx(promo, cart);
    cr_assert_not_null(ctx);
    cr_assert_eq(promo_get_pct(ctx, b), 100);
    FILE *f = tmpfile();
    cr_assert_not_null(f);
    cr_assert(promo_save(promo, f));
    fclose(f);
    free_promoctx(ctx);
    promo_set(promo, a, 2, b, 50);
    ctx = promo_get_ctx(promo, cart);
    cr_assert_not_null(ctx);
    cr_assert_eq(promo_get_pct(ctx, b), 100);
    free_promoctx(ctx);
    cr_assert(cart_add(cart, "A", 1, NULL));
    ctx = promo_get_ctx(promo, cart);
    cr_assert_not_null(ctx);
    cr_assert_eq(promo_get_pct(ctx, c), 100);
    cr_assert_eq(promo_get_pct(ctx, b), 50);
    f = tmpfile();
    cr_assert(promo_save(promo, f));
    fclose(f);
    free_promoctx(ctx);
    free_promo(promo);
    free_cart(cart);
    free_prod(a);
    free_prod(b);
    free_prod(c);
}

Test(edge_branches, gift_initialization_and_update_failures) {
    fail_alloc_after(1);
    cr_assert_null(new_gift());
    fail_alloc_disable();
    struct Gift *gift = new_gift();
    cr_assert_not_null(gift);
    struct Prod *p = new_prod("P", "Gift");
    cr_assert_not_null(p);
    size_t next = 1;
    struct Batch *b = new_batch(&next, 1, 1);
    cr_assert_eq(prod_add_batch(p, b), RES_OK);
    cr_assert_eq(gift_update(gift, p), RES_ERR);
    prod_set_price(p, 5);
    fail_alloc_after(1);
    cr_assert_eq(gift_update(gift, p), RES_FUCK);
    fail_alloc_disable();
    free_gift(gift);
    free_prod(p);
}

Test(edge_branches, store_empty_report_and_operation_failures) {
    struct Store *s = new_store();
    cr_assert_not_null(s);
    cr_assert_eq(store_report(s), RES_OK);
    FILE *empty_save = tmpfile();
    cr_assert_not_null(empty_save);
    cr_assert_eq(store_save(s, empty_save), RES_OK);
    fclose(empty_save);
    free_store(s);
    free_store(NULL);

    s = new_store();
    cr_assert_not_null(s);
    FILE *stock = tmpfile();
    cr_assert_not_null(stock);
    fputs("A###A@@@1&&&1\nB###B@@@1&&&1\nC###C@@@1&&&1\nD###D@@@1&&&1\nE###E@@@1&&&1\n", stock);
    rewind(stock);
    cr_assert_eq(store_import(s, stock, NULL), RES_OK);
    fclose(stock);
    cr_assert_eq(store_new_cart(s, "C"), RES_OK);
    fail_alloc_after(1);
    cr_assert_eq(store_cart_add(s, "C", "A", 1, NULL), RES_FUCK);
    fail_alloc_disable();
    for (const char *pid = "ABCD"; *pid; ++pid) {
        char id[2] = {*pid, '\0'};
        cr_assert_eq(store_prod_price(s, id, 10), RES_OK);
    }
    fail_alloc_after(1);
    cr_assert_eq(store_prod_price(s, "E", 10), RES_FUCK);
    fail_alloc_disable();
    free_store(s);
}
