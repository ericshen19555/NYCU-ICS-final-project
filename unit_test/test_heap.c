// Credit: Written by Gemini
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_heap.c src/data_struct/heap.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches && rm -f run_tests *.gcno *.gcda *.gcov
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_heap.c src/data_struct/heap.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches --html-details "./unit_test/coverage_heap.html" --html-title "Heap Coverage Report" && rm -f run_tests *.gcno *.gcda *.gcov

#include <criterion/criterion.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data_struct/heap.h"

/* Overflow-safe integer comparator */
static int cmp_int(const void *a, const void *b) {
    int va = *(const int *)a;
    int vb = *(const int *)b;
    return (va > vb) - (va < vb);
}

static int cmp_int_ptr(const void *a, const void *b) {
    int va = **(const int *const *)a;
    int vb = **(const int *const *)b;
    return (va > vb) - (va < vb);
}

struct HeapItem {
    int key;
    double weight;
    char tag[5];
};

static int cmp_heap_item(const void *a, const void *b) {
    const struct HeapItem *ia = (const struct HeapItem *)a;
    const struct HeapItem *ib = (const struct HeapItem *)b;
    return (ia->key > ib->key) - (ia->key < ib->key);
}

static int *int_ptr(int v) {
    int *p = malloc(sizeof(int));
    cr_assert_not_null(p);
    *p = v;
    return p;
}

static void assert_is_min_heap(const int *arr, size_t len) {
    for (size_t i = 1; i < len; i++) {
        size_t parent = (i - 1) / 2;
        cr_assert(cmp_int(&arr[parent], &arr[i]) <= 0,
                  "min-heap violated at parent=%zu (%d) > child=%zu (%d), len=%zu",
                  parent, arr[parent], i, arr[i], len);
    }
}

static void assert_multiset_eq(const int *actual, const int *expected, size_t len) {
    if (len == 0) {
        return;
    }
    int *a_copy = malloc(len * sizeof(int));
    int *e_copy = malloc(len * sizeof(int));
    cr_assert_not_null(a_copy);
    cr_assert_not_null(e_copy);
    memcpy(a_copy, actual, len * sizeof(int));
    memcpy(e_copy, expected, len * sizeof(int));
    qsort(a_copy, len, sizeof(int), cmp_int);
    qsort(e_copy, len, sizeof(int), cmp_int);
    cr_assert_eq(memcmp(a_copy, e_copy, len * sizeof(int)), 0);
    free(a_copy);
    free(e_copy);
}

/* ========================================================================= */
/* TestSuite: heap (int min-heap)                                            */
/* ========================================================================= */

TestSuite(heap);

Test(heap, edge_empty_and_single) {
    int dummy[2] = {42, 99};

    /* len == 0 */
    heapify(dummy, 0, sizeof(int), cmp_int);
    int val = 10;
    heappushpop(dummy, 0, &val, sizeof(int), cmp_int);
    cr_assert_eq(val, 10);
    cr_assert_eq(dummy[0], 42);

    /* len == 1 */
    heapify(dummy, 1, sizeof(int), cmp_int);
    cr_assert_eq(dummy[0], 42);

    heappush(dummy, 1, sizeof(int), cmp_int);
    cr_assert_eq(dummy[0], 42);

    heappop(dummy, 1, sizeof(int), cmp_int);
    cr_assert_eq(dummy[0], 42);

    /* heappushpop on len == 1: smaller, equal, larger */
    int v_small = 10;
    heappushpop(dummy, 1, &v_small, sizeof(int), cmp_int);
    cr_assert_eq(v_small, 10);
    cr_assert_eq(dummy[0], 42);

    int v_eq = 42;
    heappushpop(dummy, 1, &v_eq, sizeof(int), cmp_int);
    cr_assert_eq(v_eq, 42);
    cr_assert_eq(dummy[0], 42);

    int v_big = 100;
    heappushpop(dummy, 1, &v_big, sizeof(int), cmp_int);
    cr_assert_eq(v_big, 42);
    printf("dummy[0] = %d\n", dummy[0]);
    cr_assert_eq(dummy[0], 100);

    /* heapreplace on len == 1: smaller, equal, larger */
    int r1 = 50;
    heapreplace(dummy, 1, &r1, sizeof(int), cmp_int);
    cr_assert_eq(r1, 100);
    cr_assert_eq(dummy[0], 50);

    int r2 = 50;
    heapreplace(dummy, 1, &r2, sizeof(int), cmp_int);
    cr_assert_eq(r2, 50);
    cr_assert_eq(dummy[0], 50);

    int r3 = 200;
    heapreplace(dummy, 1, &r3, sizeof(int), cmp_int);
    cr_assert_eq(r3, 50);
    cr_assert_eq(dummy[0], 200);
}

static void check_heapify_and_sort(const int *input, size_t len) {
    int arr[16];
    int expected[16];
    memcpy(arr, input, len * sizeof(int));
    memcpy(expected, input, len * sizeof(int));
    qsort(expected, len, sizeof(int), cmp_int);

    heapify(arr, len, sizeof(int), cmp_int);
    assert_is_min_heap(arr, len);
    assert_multiset_eq(arr, expected, len);

    /* Repeated heappop (STL pop_heap -> sort_heap descending) */
    for (size_t cur = len; cur > 0; cur--) {
        int top = arr[0];
        cr_assert_eq(top, expected[len - cur]);
        heappop(arr, cur, sizeof(int), cmp_int);
        cr_assert_eq(arr[cur - 1], top);
        assert_is_min_heap(arr, cur - 1);
    }

    /* After len pops, arr[0..len) is sorted descending */
    for (size_t i = 0; i < len; i++) {
        cr_assert_eq(arr[i], expected[len - 1 - i]);
    }
}

static void permute_and_test(int *buf, size_t idx, size_t len) {
    if (idx == len) {
        check_heapify_and_sort(buf, len);
        return;
    }
    for (size_t i = idx; i < len; i++) {
        int tmp = buf[idx];
        buf[idx] = buf[i];
        buf[i] = tmp;

        permute_and_test(buf, idx + 1, len);

        tmp = buf[idx];
        buf[idx] = buf[i];
        buf[i] = tmp;
    }
}

Test(heap, heapify_and_pop_all_small_permutations) {
    /* All permutations for len = 1..5 (1 + 2 + 6 + 24 + 120 = 153 cases) */
    for (size_t len = 1; len <= 5; len++) {
        int buf[5];
        for (size_t i = 0; i < len; i++) {
            buf[i] = (int)(i + 1) * 10;
        }
        permute_and_test(buf, 0, len);
    }

    /* Permutations with duplicates and extreme INT_MIN/INT_MAX */
    int dups[] = {5, 5, 1, 5};
    permute_and_test(dups, 0, 4);

    int extremes[] = {INT_MAX, 0, INT_MIN, -1};
    permute_and_test(extremes, 0, 4);
}

Test(heap, push_pop_sift_branches_and_duplicates) {
    int arr[64];
    size_t len = 0;

    /* 1) Push strictly decreasing -> every push sifts all the way to root */
    for (int v = 30; v >= 1; v--) {
        arr[len++] = v;
        heappush(arr, len, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);
        cr_assert_eq(arr[0], v);
    }

    /* Pop all -> strictly ascending [1..30] */
    for (int expected = 1; expected <= 30; expected++) {
        cr_assert_eq(arr[0], expected);
        heappop(arr, len, sizeof(int), cmp_int);
        cr_assert_eq(arr[len - 1], expected);
        len--;
        assert_is_min_heap(arr, len);
    }
    cr_assert_eq(len, 0);

    /* 2) Push strictly increasing -> zero swaps */
    for (int v = 1; v <= 15; v++) {
        arr[len++] = v;
        heappush(arr, len, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);
        cr_assert_eq(arr[0], 1);
    }

    /* 3) Push intermediate value stopping midway (not reaching root) */
    arr[len++] = 4;
    heappush(arr, len, sizeof(int), cmp_int);
    assert_is_min_heap(arr, len);
    cr_assert_eq(arr[0], 1);

    /* 4) Push duplicate values */
    for (int k = 0; k < 5; k++) {
        arr[len++] = 4;
        heappush(arr, len, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);
    }
}

Test(heap, replace_and_pushpop_all_sift_cases) {
    /*
     * Tree structure for len == 7:
     *          10
     *        /    \
     *      20      30
     *     /  \    /  \
     *    40  50  60  70
     * Covers: right < left, left < right, multi-level sift, stop at root, stop at level 1.
     */
    int base7[] = {10, 20, 30, 40, 50, 60, 70};
    int arr[8];

    /* heapreplace: new value < children (stays at root) */
    memcpy(arr, base7, sizeof(base7));
    int v = 5;
    heapreplace(arr, 7, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    cr_assert_eq(arr[0], 5);
    assert_is_min_heap(arr, 7);

    /* heapreplace: new value between left (20) and right (30) -> sifts left, stops at level 1 */
    memcpy(arr, base7, sizeof(base7));
    v = 25;
    heapreplace(arr, 7, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    cr_assert_eq(arr[0], 20);
    assert_is_min_heap(arr, 7);

    /* heapreplace: mirror children so right < left, sift goes right */
    int mirror7[] = {10, 30, 20, 60, 70, 40, 50};
    memcpy(arr, mirror7, sizeof(mirror7));
    v = 100;
    heapreplace(arr, 7, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    cr_assert_eq(arr[0], 20);
    assert_is_min_heap(arr, 7);

    /* heapreplace on even len == 6 (node 2 has ONLY left child 60, no right child) */
    int even6[] = {10, 30, 20, 40, 50, 60};
    memcpy(arr, even6, sizeof(even6));
    v = 100;
    heapreplace(arr, 6, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    assert_is_min_heap(arr, 6);

    /* heapreplace when left == right child */
    int eq3[] = {10, 20, 20};
    memcpy(arr, eq3, sizeof(eq3));
    v = 30;
    heapreplace(arr, 3, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    cr_assert_eq(arr[0], 20);
    assert_is_min_heap(arr, 3);

    /* heappushpop: value < root (no heap modification) */
    memcpy(arr, base7, sizeof(base7));
    v = 1;
    heappushpop(arr, 7, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 1);
    cr_assert_eq(memcmp(arr, base7, sizeof(base7)), 0);

    /* heappushpop: value == root */
    memcpy(arr, base7, sizeof(base7));
    v = 10;
    heappushpop(arr, 7, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    assert_is_min_heap(arr, 7);

    /* heappushpop: value > max, deep sift down on both odd (7) and even (6) len */
    memcpy(arr, base7, sizeof(base7));
    v = 999;
    heappushpop(arr, 7, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    cr_assert_eq(arr[0], 20);
    assert_is_min_heap(arr, 7);

    memcpy(arr, even6, sizeof(even6));
    v = 999;
    heappushpop(arr, 6, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    assert_is_min_heap(arr, 6);

    /* len == 2 (only left child): test value < left, == left, > left */
    int pair2[] = {10, 20};
    memcpy(arr, pair2, sizeof(pair2));
    v = 15;
    heapreplace(arr, 2, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    cr_assert_eq(arr[0], 15);
    cr_assert_eq(arr[1], 20);

    memcpy(arr, pair2, sizeof(pair2));
    v = 25;
    heappushpop(arr, 2, &v, sizeof(int), cmp_int);
    cr_assert_eq(v, 10);
    cr_assert_eq(arr[0], 20);
    cr_assert_eq(arr[1], 25);
}

Test(heap, exact_allocation_asan_oob_check) {
    /*
     * Allocate EXACTLY len * sizeof(int) bytes on heap so any off-by-one read/write
     * at arr[len] immediately triggers ASan heap-buffer-overflow.
     */
    for (size_t len = 1; len <= 16; len++) {
        int *arr = malloc(len * sizeof(int));
        cr_assert_not_null(arr);
        for (size_t i = 0; i < len; i++) {
            arr[i] = (int)(len - i) * 7;
        }
        heapify(arr, len, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);

        int r = 9999;
        heapreplace(arr, len, &r, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);

        int pp1 = -9999;
        heappushpop(arr, len, &pp1, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);

        int pp2 = 5000;
        heappushpop(arr, len, &pp2, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);

        /* heappush on exact buffer where last slot is newly placed item */
        arr[len - 1] = -5000;
        heapify(arr, len - 1, sizeof(int), cmp_int);
        heappush(arr, len, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len);

        heappop(arr, len, sizeof(int), cmp_int);
        assert_is_min_heap(arr, len - 1);

        free(arr);
    }
}

/* Exhaustive pairwise operation matrix + shadow multiset model */
enum HeapOp {
    HOP_PUSH_MIN = 0,
    HOP_PUSH_MID,
    HOP_PUSH_MAX,
    HOP_PUSH_DUP,
    HOP_POP,
    HOP_REPLACE_MIN,
    HOP_REPLACE_MID,
    HOP_REPLACE_MAX,
    HOP_REPLACE_DUP,
    HOP_PUSHPOP_MIN,
    HOP_PUSHPOP_MID,
    HOP_PUSHPOP_MAX,
    HOP_PUSHPOP_DUP,
    HOP_HEAPIFY_APPEND,
    HOP_COUNT
};

struct ShadowHeap {
    int expected[64];
    size_t len;
};

static int shadow_min(const struct ShadowHeap *s) {
    int m = s->expected[0];
    for (size_t i = 1; i < s->len; i++) {
        if (s->expected[i] < m) {
            m = s->expected[i];
        }
    }
    return m;
}

static int shadow_max(const struct ShadowHeap *s) {
    int m = s->expected[0];
    for (size_t i = 1; i < s->len; i++) {
        if (s->expected[i] > m) {
            m = s->expected[i];
        }
    }
    return m;
}

static void shadow_replace_one(struct ShadowHeap *s, int old_val, int new_val) {
    for (size_t i = 0; i < s->len; i++) {
        if (s->expected[i] == old_val) {
            s->expected[i] = new_val;
            return;
        }
    }
    cr_assert_fail("old_val %d not found in shadow heap", old_val);
}

static void shadow_remove_one(struct ShadowHeap *s, int old_val) {
    for (size_t i = 0; i < s->len; i++) {
        if (s->expected[i] == old_val) {
            s->expected[i] = s->expected[s->len - 1];
            s->len--;
            return;
        }
    }
    cr_assert_fail("old_val %d not found in shadow heap", old_val);
}

static void assert_heap_shadow(const int *arr, size_t len, const struct ShadowHeap *s) {
    cr_assert_eq(len, s->len);
    assert_is_min_heap(arr, len);
    assert_multiset_eq(arr, s->expected, len);
    if (len > 0) {
        cr_assert_eq(arr[0], shadow_min(s));
    }
}

static int pick_val_for_op(const struct ShadowHeap *s, enum HeapOp op, int seed) {
    if (s->len == 0) {
        return seed;
    }
    int mn = shadow_min(s);
    int mx = shadow_max(s);
    switch (op) {
        case HOP_PUSH_MIN:
        case HOP_REPLACE_MIN:
        case HOP_PUSHPOP_MIN:
            return mn - 5;
        case HOP_PUSH_MID:
        case HOP_REPLACE_MID:
        case HOP_PUSHPOP_MID:
            return mn + (mx - mn) / 2 + 1;
        case HOP_PUSH_MAX:
        case HOP_REPLACE_MAX:
        case HOP_PUSHPOP_MAX:
            return mx + 5;
        case HOP_PUSH_DUP:
        case HOP_REPLACE_DUP:
        case HOP_PUSHPOP_DUP:
            return mn;
        default:
            return seed;
    }
}

static void apply_heap_op(int *arr, size_t *len, struct ShadowHeap *s, enum HeapOp op, int seed) {
    switch (op) {
        case HOP_PUSH_MIN:
        case HOP_PUSH_MID:
        case HOP_PUSH_MAX:
        case HOP_PUSH_DUP: {
            int val = pick_val_for_op(s, op, seed);
            arr[*len] = val;
            (*len)++;
            heappush(arr, *len, sizeof(int), cmp_int);
            s->expected[s->len++] = val;
            break;
        }
        case HOP_POP: {
            if (*len > 0) {
                int old_min = shadow_min(s);
                heappop(arr, *len, sizeof(int), cmp_int);
                (*len)--;
                cr_assert_eq(arr[*len], old_min);
                shadow_remove_one(s, old_min);
            }
            break;
        }
        case HOP_REPLACE_MIN:
        case HOP_REPLACE_MID:
        case HOP_REPLACE_MAX:
        case HOP_REPLACE_DUP: {
            if (*len > 0) {
                int old_min = shadow_min(s);
                int val = pick_val_for_op(s, op, seed);
                int orig = val;
                heapreplace(arr, *len, &val, sizeof(int), cmp_int);
                cr_assert_eq(val, old_min);
                shadow_replace_one(s, old_min, orig);
            }
            break;
        }
        case HOP_PUSHPOP_MIN:
        case HOP_PUSHPOP_MID:
        case HOP_PUSHPOP_MAX:
        case HOP_PUSHPOP_DUP: {
            int val = pick_val_for_op(s, op, seed);
            int orig = val;
            if (*len == 0) {
                heappushpop(arr, 0, &val, sizeof(int), cmp_int);
                cr_assert_eq(val, orig);
            } else {
                int old_min = shadow_min(s);
                heappushpop(arr, *len, &val, sizeof(int), cmp_int);
                if (orig <= old_min) {
                    cr_assert_eq(val, orig);
                } else {
                    cr_assert_eq(val, old_min);
                    shadow_replace_one(s, old_min, orig);
                }
            }
            break;
        }
        case HOP_HEAPIFY_APPEND: {
            int extras[3] = {seed + 30, seed - 20, seed + 5};
            for (size_t i = 0; i < 3; i++) {
                arr[*len + i] = extras[i];
                s->expected[s->len++] = extras[i];
            }
            *len += 3;
            heapify(arr, *len, sizeof(int), cmp_int);
            break;
        }
        case HOP_COUNT:
            break;
    }
}

Test(heap, pairwise_heap_permutations) {
    const size_t init_lens[] = {0, 1, 2, 3, 6, 7};
    const size_t num_inits = sizeof(init_lens) / sizeof(init_lens[0]);

    for (size_t idx = 0; idx < num_inits; idx++) {
        size_t init_len = init_lens[idx];
        for (int opA = 0; opA < HOP_COUNT; opA++) {
            for (int opB = 0; opB < HOP_COUNT; opB++) {
                int arr[64];
                struct ShadowHeap s = {.len = 0};
                size_t len = init_len;

                for (size_t i = 0; i < init_len; i++) {
                    int val = (int)(i + 1) * 10;
                    arr[i] = val;
                    s.expected[s.len++] = val;
                }
                heapify(arr, len, sizeof(int), cmp_int);
                assert_heap_shadow(arr, len, &s);

                apply_heap_op(arr, &len, &s, (enum HeapOp)opA, 15);
                assert_heap_shadow(arr, len, &s);

                apply_heap_op(arr, &len, &s, (enum HeapOp)opB, 25);
                assert_heap_shadow(arr, len, &s);
            }
        }
    }
}

Test(heap, long_mixed_sequence_stress) {
    int arr[64];
    struct ShadowHeap s = {.len = 0};
    size_t len = 0;

    uint32_t rng = 0x12345678u;
    for (int step = 0; step < 500; step++) {
        rng = rng * 1664525u + 1013904223u;
        int val = (int)(rng % 100) - 50;

        uint32_t choice = (rng >> 16) % 5;
        if (len >= 40) {
            choice = 1; /* keep bounded inside arr[64] */
        }

        if (choice == 0) {
            arr[len++] = val;
            heappush(arr, len, sizeof(int), cmp_int);
            s.expected[s.len++] = val;
        } else if (choice == 1 && len > 0) {
            int old_min = shadow_min(&s);
            heappop(arr, len, sizeof(int), cmp_int);
            len--;
            cr_assert_eq(arr[len], old_min);
            shadow_remove_one(&s, old_min);
        } else if (choice == 2 && len > 0) {
            int old_min = shadow_min(&s);
            int orig = val;
            heapreplace(arr, len, &val, sizeof(int), cmp_int);
            cr_assert_eq(val, old_min);
            shadow_replace_one(&s, old_min, orig);
        } else if (choice == 3) {
            int orig = val;
            if (len == 0) {
                heappushpop(arr, 0, &val, sizeof(int), cmp_int);
                cr_assert_eq(val, orig);
            } else {
                int old_min = shadow_min(&s);
                heappushpop(arr, len, &val, sizeof(int), cmp_int);
                if (orig <= old_min) {
                    cr_assert_eq(val, orig);
                } else {
                    cr_assert_eq(val, old_min);
                    shadow_replace_one(&s, old_min, orig);
                }
            }
        } else if (len <= 35) {
            size_t add = 3;
            for (size_t k = 0; k < add; k++) {
                rng = rng * 1664525u + 1013904223u;
                int v = (int)(rng % 100) - 50;
                arr[len + k] = v;
                s.expected[s.len++] = v;
            }
            len += add;
            heapify(arr, len, sizeof(int), cmp_int);
        }

        assert_heap_shadow(arr, len, &s);
    }
}

/* ========================================================================= */
/* TestSuite: heap_ptr (int * min-heap, LeakSanitizer checks pointer safety) */
/* ========================================================================= */

TestSuite(heap_ptr);

Test(heap_ptr, pointer_elements_and_no_leaks) {
    int *arr[16];
    int raw[] = {40, 10, 30, 50, 20, 60, 15, 35};
    size_t len = sizeof(raw) / sizeof(raw[0]);

    for (size_t i = 0; i < len; i++) {
        arr[i] = int_ptr(raw[i]);
    }
    heapify(arr, len, sizeof(int *), cmp_int_ptr);
    cr_assert_eq(*arr[0], 10);

    /* Push new min pointer */
    arr[len++] = int_ptr(5);
    heappush(arr, len, sizeof(int *), cmp_int_ptr);
    cr_assert_eq(*arr[0], 5);

    /* heapreplace swaps out old min pointer */
    int *rep = int_ptr(25);
    heapreplace(arr, len, &rep, sizeof(int *), cmp_int_ptr);
    cr_assert_eq(*rep, 5);
    free(rep);
    cr_assert_eq(*arr[0], 10);

    /* heappushpop smaller (returned untouched) */
    int *pp_small = int_ptr(2);
    heappushpop(arr, len, &pp_small, sizeof(int *), cmp_int_ptr);
    cr_assert_eq(*pp_small, 2);
    free(pp_small);
    cr_assert_eq(*arr[0], 10);

    /* heappushpop larger (swapped with old min) */
    int *pp_big = int_ptr(99);
    heappushpop(arr, len, &pp_big, sizeof(int *), cmp_int_ptr);
    cr_assert_eq(*pp_big, 10);
    free(pp_big);
    cr_assert_eq(*arr[0], 15);

    /* Pop all in sorted order and free */
    int prev = INT_MIN;
    while (len > 0) {
        int cur = *arr[0];
        cr_assert(cur >= prev);
        prev = cur;
        heappop(arr, len, sizeof(int *), cmp_int_ptr);
        len--;
        free(arr[len]);
    }
}

/* ========================================================================= */
/* TestSuite: heap_struct (non-power-of-2 struct stride check)               */
/* ========================================================================= */

TestSuite(heap_struct);

Test(heap_struct, struct_stride_and_field_integrity) {
    struct HeapItem items[8] = {
        {.key = 40, .weight = 4.0, .tag = "d"},
        {.key = 10, .weight = 1.0, .tag = "a"},
        {.key = 30, .weight = 3.0, .tag = "c"},
        {.key = 20, .weight = 2.0, .tag = "b"},
    };
    size_t len = 4;

    heapify(items, len, sizeof(struct HeapItem), cmp_heap_item);
    cr_assert_eq(items[0].key, 10);
    cr_assert_str_eq(items[0].tag, "a");

    items[len++] = (struct HeapItem){.key = 5, .weight = 0.5, .tag = "z"};
    heappush(items, len, sizeof(struct HeapItem), cmp_heap_item);
    cr_assert_eq(items[0].key, 5);
    cr_assert_str_eq(items[0].tag, "z");

    struct HeapItem rep = {.key = 25, .weight = 2.5, .tag = "mid"};
    heapreplace(items, len, &rep, sizeof(struct HeapItem), cmp_heap_item);
    cr_assert_eq(rep.key, 5);
    cr_assert_str_eq(rep.tag, "z");
    cr_assert_eq(items[0].key, 10);

    struct HeapItem pp = {.key = 15, .weight = 1.5, .tag = "low"};
    heappushpop(items, len, &pp, sizeof(struct HeapItem), cmp_heap_item);
    cr_assert_eq(pp.key, 10);
    cr_assert_str_eq(pp.tag, "a");
    cr_assert_eq(items[0].key, 15);
    cr_assert_str_eq(items[0].tag, "low");

    int expected_keys[] = {15, 20, 25, 30, 40};
    const char *expected_tags[] = {"low", "b", "mid", "c", "d"};
    for (size_t i = 0; i < 5; i++) {
        cr_assert_eq(items[0].key, expected_keys[i]);
        cr_assert_str_eq(items[0].tag, expected_tags[i]);
        heappop(items, len, sizeof(struct HeapItem), cmp_heap_item);
        len--;
    }
}