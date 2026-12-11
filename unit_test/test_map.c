// Credit: Written by Gemini
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_map.c src/data_struct/map.c src/data_struct/linked_list.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches && rm -f run_tests *.gcno *.gcda *.gcov
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_map.c src/data_struct/map.c src/data_struct/linked_list.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches --html-details "./unit_test/coverage_map.html" --html-title "Map Coverage Report" && rm -f run_tests *.gcno *.gcda *.gcov

#include <criterion/criterion.h>
#include <stdint.h>
#include <stdlib.h>

#include "data_struct/map.h"

static struct Map *mp = NULL;

static size_t hash_int(const void *key) {
    uint32_t x = (uint32_t)(*(const int *)key);
    x = ((x >> 16) ^ x) * 0x45d9f3bU;
    x = ((x >> 16) ^ x) * 0x45d9f3bU;
    x = (x >> 16) ^ x;
    return (size_t)x;
}

static size_t hash_collide(const void *key) {
    (void)key;
    return 42;
}

static bool equal_int(const void *k1, const void *k2) {
    return *(const int *)k1 == *(const int *)k2;
}

static size_t hash_int_ptr(const void *key) {
    return hash_int(*(const int *const *)key);
}

static bool equal_int_ptr(const void *k1, const void *k2) {
    return **(const int *const *)k1 == **(const int *const *)k2;
}

static void free_int_ptr(void *p) {
    free(*(int **)p);
}

static int *int_ptr(int v) {
    int *p = malloc(sizeof(int));
    cr_assert_not_null(p);
    *p = v;
    return p;
}

static void setup_int(void) {
    mp = new_map(sizeof(int), sizeof(int), hash_int, equal_int, NULL, NULL);
    cr_assert_not_null(mp);
}

static void setup_collide(void) {
    mp = new_map(sizeof(int), sizeof(int), hash_collide, equal_int, NULL, NULL);
    cr_assert_not_null(mp);
}

static void setup_ptr(void) {
    mp = new_map(sizeof(int *), sizeof(int *), hash_int_ptr, equal_int_ptr, free_int_ptr, free_int_ptr);
    cr_assert_not_null(mp);
}

static void setup_set(void) {
    mp = new_map(sizeof(int), 0, hash_int, equal_int, NULL, NULL);
    cr_assert_not_null(mp);
}

static void setup_set_ptr(void) {
    mp = new_map(sizeof(int *), 0, hash_int_ptr, equal_int_ptr, free_int_ptr, NULL);
    cr_assert_not_null(mp);
}

static void teardown(void) {
    free_map(mp);
}

TestSuite(map_int, .init = setup_int, .fini = teardown);
TestSuite(map_collide, .init = setup_collide, .fini = teardown);
TestSuite(map_ptr, .init = setup_ptr, .fini = teardown);
TestSuite(hash_set, .init = setup_set, .fini = teardown);
TestSuite(hash_set_ptr, .init = setup_set_ptr, .fini = teardown);

Test(map_int, new_empty) {
    int k = 1;
    cr_assert(map_empty(mp));
    cr_assert_eq(map_size(mp), 0);
    cr_assert_eq(map_begin(mp), map_end(mp));
    cr_assert_eq(map_find(mp, &k), map_end(mp));
    cr_assert_not(map_contains(mp, &k));
    cr_assert_not(map_erase(mp, &k));
}

Test(map_int, insert_and_lookup) {
    int k1 = 10, v1 = 100;
    int k2 = 20, v2 = 200;
    int v1_dup = 999;

    struct MapEntry *e1 = map_insert(mp, &k1, &v1);
    cr_assert_not_null(e1);
    cr_assert_not(map_empty(mp));
    cr_assert_eq(map_size(mp), 1);
    cr_assert_eq(*(const int *)map_entry_key(mp, e1), 10);
    cr_assert_eq(*(int *)map_entry_val(mp, e1), 100);
    cr_assert(map_contains(mp, &k1));
    cr_assert_eq(map_find(mp, &k1), e1);

    /* Duplicate key must not overwrite value */
    struct MapEntry *e1_dup = map_insert(mp, &k1, &v1_dup);
    cr_assert_eq(e1_dup, e1);
    cr_assert_eq(map_size(mp), 1);
    cr_assert_eq(*(int *)map_entry_val(mp, e1), 100);

    struct MapEntry *e2 = map_insert(mp, &k2, &v2);
    cr_assert_not_null(e2);
    cr_assert_eq(map_size(mp), 2);
    cr_assert_eq(*(int *)map_entry_val(mp, map_find(mp, &k2)), 200);
}

Test(map_int, assign) {
    int k1 = 10, v1 = 100, v1_new = 150;

    /* Assign inserts when key is absent */
    struct MapEntry *e1 = map_assign(mp, &k1, &v1);
    cr_assert_not_null(e1);
    cr_assert_eq(map_size(mp), 1);
    cr_assert_eq(*(int *)map_entry_val(mp, e1), 100);

    /* Assign overwrites when key exists */
    struct MapEntry *e1_updated = map_assign(mp, &k1, &v1_new);
    cr_assert_eq(e1_updated, e1);
    cr_assert_eq(map_size(mp), 1);
    cr_assert_eq(*(int *)map_entry_val(mp, e1_updated), 150);
}

Test(map_int, erase_and_iterate) {
    for (int i = 0; i < 10; ++i) {
        int val = i * 10;
        cr_assert_not_null(map_insert(mp, &i, &val));
    }
    cr_assert_eq(map_size(mp), 10);

    int missing = 999;
    cr_assert_not(map_erase(mp, &missing));

    int k3 = 3;
    cr_assert(map_erase(mp, &k3));
    cr_assert_not(map_contains(mp, &k3));
    cr_assert_eq(map_size(mp), 9);

    /* Erase even keys while iterating via map_erase_entry */
    size_t visited = 0;
    struct MapEntry *it = map_begin(mp);
    while (it != map_end(mp)) {
        int k = *(const int *)map_entry_key(mp, it);
        int v = *(int *)map_entry_val(mp, it);
        cr_assert_eq(v, k * 10);
        ++visited;
        if (k % 2 == 0) {
            it = map_erase_entry(mp, it);
        } else {
            it = map_entry_next(mp, it);
        }
    }
    cr_assert_eq(visited, 9);
    cr_assert_eq(map_size(mp), 4); /* remaining: 1, 5, 7, 9 */
}

Test(map_int, rehash_and_reserve) {
    size_t init_cap = map_capacity(mp);

    /* Reserve smaller than current capacity is a no-op */
    cr_assert(map_reserve(mp, 0));
    cr_assert_eq(map_capacity(mp), init_cap);

    /* Reserve larger capacity */
    cr_assert(map_reserve(mp, 64));
    cr_assert_geq(map_capacity(mp), 64);

    /* Insert enough elements to trigger automatic rehash */
    for (int i = 0; i < 200; ++i) {
        int val = i + 1000;
        cr_assert_not_null(map_insert(mp, &i, &val));
    }
    cr_assert_eq(map_size(mp), 200);
    cr_assert_geq(map_capacity(mp), 200);

    /* Rehash to explicit larger capacity */
    size_t cap_before = map_capacity(mp);
    cr_assert(map_rehash(mp, cap_before * 2));
    cr_assert_geq(map_capacity(mp), cap_before * 2);

    /* Rehash to capacity smaller than element count (clamped to valid load) */
    cr_assert(map_rehash(mp, 1));
    cr_assert_eq(map_size(mp), 200);

    for (int i = 0; i < 200; ++i) {
        struct MapEntry *e = map_find(mp, &i);
        cr_assert_neq(e, map_end(mp));
        cr_assert_eq(*(int *)map_entry_val(mp, e), i + 1000);
    }
}

Test(map_int, clear_and_free_null) {
    map_clear(mp);
    cr_assert(map_empty(mp));

    for (int i = 1; i <= 5; ++i) {
        int v = i * 100;
        map_insert(mp, &i, &v);
    }
    cr_assert_eq(map_size(mp), 5);

    map_clear(mp);
    cr_assert(map_empty(mp));
    cr_assert_eq(map_size(mp), 0);
    cr_assert_eq(map_begin(mp), map_end(mp));

    /* Reusable after clear */
    int k = 42, v = 420;
    cr_assert_not_null(map_insert(mp, &k, &v));
    cr_assert_eq(map_size(mp), 1);
    cr_assert_eq(*(int *)map_entry_val(mp, map_find(mp, &k)), 420);

    free_map(NULL);
}

Test(map_collide, bucket_chain_operations) {
    int k1 = 1, k2 = 2, k3 = 3, k4 = 4, k_missing = 5;
    int v1 = 10, v2 = 20, v3 = 30, v4 = 40, v2_new = 25;

    cr_assert_not_null(map_insert(mp, &k1, &v1));
    cr_assert_not_null(map_insert(mp, &k2, &v2));
    cr_assert_not_null(map_insert(mp, &k3, &v3));
    cr_assert_not_null(map_insert(mp, &k4, &v4));

    /* Search miss inside a non-empty colliding bucket */
    cr_assert_eq(map_find(mp, &k_missing), map_end(mp));
    cr_assert_not(map_erase(mp, &k_missing));

    /* Duplicate insert & assign inside colliding bucket */
    cr_assert_eq(*(int *)map_entry_val(mp, map_insert(mp, &k2, &v2_new)), 20);
    cr_assert_eq(*(int *)map_entry_val(mp, map_assign(mp, &k2, &v2_new)), 25);

    /* Erase middle, first, and last in colliding bucket */
    cr_assert(map_erase(mp, &k2));
    cr_assert(map_erase(mp, &k1));
    cr_assert(map_erase(mp, &k4));
    cr_assert_eq(map_size(mp), 1);
    cr_assert_eq(*(int *)map_entry_val(mp, map_find(mp, &k3)), 30);

    /* Erase final remaining node in bucket */
    struct MapEntry *last = map_find(mp, &k3);
    cr_assert_eq(map_erase_entry(mp, last), map_end(mp));
    cr_assert(map_empty(mp));
}

Test(map_collide, missing_key_after_hash_collision) {
    int existing = 10;
    int value = 100;
    int missing = 20;
    cr_assert_not_null(map_insert(mp, &existing, &value));
    cr_assert_not(map_contains(mp, &missing));
}

Test(map_ptr, ownership_lifecycle) {
    int *k1 = int_ptr(1);
    int *v1 = int_ptr(10);
    int *k2 = int_ptr(2), *v2 = int_ptr(20);
    int *k3 = int_ptr(3), *v3 = int_ptr(30);

    cr_assert_not_null(map_insert(mp, &k1, &v1));
    cr_assert_not_null(map_insert(mp, &k2, &v2));
    cr_assert_not_null(map_insert(mp, &k3, &v3));

    /* Duplicate insert does not take ownership of rejected pointers */
    int *k1_dup = int_ptr(1), *v1_dup = int_ptr(99);
    struct MapEntry *e1 = map_insert(mp, &k1_dup, &v1_dup);
    cr_assert_eq(**(int **)map_entry_val(mp, e1), 10);
    free(k1_dup);
    free(v1_dup);

    /* Assign overwrites and frees old value */
    int *v1_updated = int_ptr(15);
    cr_assert_eq(map_assign(mp, map_entry_key(mp, e1), &v1_updated), e1);
    cr_assert_eq(**(int **)map_entry_val(mp, e1), 15);

    /* Erase frees both key and value for k2; k1 and k3 freed in teardown */
    int lookup2_val = 2;
    int *lookup2 = &lookup2_val;
    cr_assert(map_erase(mp, &lookup2));
    cr_assert_eq(map_size(mp), 2);
}

Test(hash_set, zero_val_size_operations) {
    int a = 10, b = 20, c = 30, d = 40;

    cr_assert(map_empty(mp));
    struct MapEntry *ea = map_insert(mp, &a, NULL);
    cr_assert_not_null(ea);
    cr_assert_eq(map_size(mp), 1);
    cr_assert_eq(*(const int *)map_entry_key(mp, ea), 10);
    cr_assert(map_contains(mp, &a));

    /* Duplicate insert and assign in set mode */
    cr_assert_eq(map_insert(mp, &a, NULL), ea);
    cr_assert_eq(map_assign(mp, &a, NULL), ea);
    cr_assert_eq(map_size(mp), 1);

    /* Assign inserts new key in set mode */
    cr_assert_not_null(map_assign(mp, &b, NULL));
    cr_assert_not_null(map_insert(mp, &c, NULL));
    cr_assert_not_null(map_insert(mp, &d, NULL));
    cr_assert_eq(map_size(mp), 4);

    /* Rehash in set mode */
    cr_assert(map_rehash(mp, 32));
    cr_assert_eq(map_size(mp), 4);

    /* Iterate and count elements */
    int sum = 0;
    for (struct MapEntry *it = map_begin(mp); it != map_end(mp); it = map_entry_next(mp, it)) {
        sum += *(const int *)map_entry_key(mp, it);
    }
    cr_assert_eq(sum, 100);

    cr_assert(map_erase(mp, &b));
    cr_assert_not(map_contains(mp, &b));
    cr_assert_eq(map_size(mp), 3);

    map_clear(mp);
    cr_assert(map_empty(mp));
}

Test(hash_set_ptr, pointer_keys_zero_val_size) {
    int *k1 = int_ptr(100), *k2 = int_ptr(200), *k3 = int_ptr(300);

    cr_assert_not_null(map_insert(mp, &k1, NULL));
    cr_assert_not_null(map_assign(mp, &k2, NULL));
    cr_assert_not_null(map_insert(mp, &k3, NULL));
    cr_assert_eq(map_size(mp), 3);

    /* Erase frees k2; k1 and k3 freed on clear/teardown */
    int target_val = 200;
    int *target = &target_val;
    cr_assert(map_erase(mp, &target));
    cr_assert_eq(map_size(mp), 2);

    map_clear(mp);
    cr_assert(map_empty(mp));
}
