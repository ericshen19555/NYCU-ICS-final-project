// Credit: Written by Gemini
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_vector.c src/data_struct/vector.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches && rm -f run_tests *.gcno *.gcda *.gcov
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_vector.c src/data_struct/vector.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches --html-details "./unit_test/coverage_vector.html" --html-title "Vector Coverage Report" && rm -f run_tests *.gcno *.gcda *.gcov

#include <criterion/criterion.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "data_struct/vector.h"

static struct Vector *vec = NULL;
static size_t free_call_count = 0;
static size_t non_null_free_count = 0;

void setup(void) {
    vec = new_vector(sizeof(int), NULL);
    cr_assert_not_null(vec);
}

void free_int_ptr(void *p) {
    int *ptr = *(int **)p;
    free_call_count++;
    if (ptr != NULL) {
        non_null_free_count++;
        free(ptr);
    }
}

void setup_ptr(void) {
    free_call_count = 0;
    non_null_free_count = 0;
    vec = new_vector(sizeof(int *), free_int_ptr);
    cr_assert_not_null(vec);
}

struct TestItem {
    int id;
    char tag[13];
    double score;
};

void setup_struct(void) {
    vec = new_vector(sizeof(struct TestItem), NULL);
    cr_assert_not_null(vec);
}

void teardown(void) {
    free_vector(vec);
    vec = NULL;
}

static int *int_ptr(int v) {
    int *p = malloc(sizeof(int));
    cr_assert_not_null(p);
    *p = v;
    return p;
}

static void reset_free_counters(void) {
    free_call_count = 0;
    non_null_free_count = 0;
}

/* ========================================================================= */
/* TestSuite: vector (int, free_fn = NULL)                                   */
/* ========================================================================= */

TestSuite(vector, .init = setup, .fini = teardown);

Test(vector, new_empty) {
    puts("***[new_empty] start");
    cr_assert(vector_empty(vec));
    cr_assert_eq(vector_size(vec), 0);
    cr_assert_eq(vector_capacity(vec), 0);
    cr_assert_eq(vector_begin(vec), vector_end(vec));
    cr_assert_null(vector_at(vec, 0));
    cr_assert_null(vector_at(vec, 1));
    cr_assert_null(vector_at(vec, SIZE_MAX));
    puts("***[new_empty] OK");
}

Test(vector, push_pop_back_and_growth) {
    const int n = 64;
    for (int i = 0; i < n; i++) {
        int val = i * 10;
        int *slot = vector_push_back(vec, &val);
        cr_assert_not_null(slot);
        cr_assert_eq(*slot, val);
        cr_assert_eq(slot, vector_back(vec));
        cr_assert_not(vector_empty(vec));
        cr_assert_eq(vector_size(vec), (size_t)(i + 1));
        cr_assert(vector_capacity(vec) >= vector_size(vec));
        cr_assert_eq(*(int *)vector_front(vec), 0);
        cr_assert_eq(*(int *)vector_back(vec), val);
    }

    cr_assert_eq(vector_data(vec), vector_begin(vec));
    cr_assert_eq((char *)vector_end(vec), (char *)vector_begin(vec) + (size_t)n * sizeof(int));

    for (int i = 0; i < n; i++) {
        cr_assert_eq(*(int *)vector_get(vec, (size_t)i), i * 10);
        cr_assert_eq(*(int *)vector_at(vec, (size_t)i), i * 10);
    }
    cr_assert_null(vector_at(vec, (size_t)n));

    for (int i = n - 1; i >= 0; i--) {
        cr_assert_eq(*(int *)vector_back(vec), i * 10);
        vector_pop_back(vec);
        cr_assert_eq(vector_size(vec), (size_t)i);
    }
    cr_assert(vector_empty(vec));
    cr_assert_eq(vector_begin(vec), vector_end(vec));

    /* Reuse after popping down to empty */
    int again = 999;
    int *p = vector_push_back(vec, &again);
    cr_assert_not_null(p);
    cr_assert_eq(vector_size(vec), 1);
    cr_assert_eq(*(int *)vector_front(vec), again);
    cr_assert_eq(*(int *)vector_back(vec), again);
}

Test(vector, insert_positions_and_realloc) {
    int a = 10, b = 20, c = 30, d = 40, e = 50;

    /* Insert into empty vector */
    int *pa = vector_insert(vec, vector_begin(vec), &a);
    cr_assert_not_null(pa);
    cr_assert_eq(*pa, a);
    cr_assert_eq(vector_size(vec), 1);

    /* Insert at end */
    int *pe = vector_insert(vec, vector_end(vec), &e);
    cr_assert_not_null(pe);
    cr_assert_eq(*pe, e);
    cr_assert_eq(vector_size(vec), 2);

    /* Insert at front */
    int *p0 = vector_insert(vec, vector_begin(vec), &b);
    cr_assert_not_null(p0);
    cr_assert_eq(*p0, b);
    cr_assert_eq(vector_size(vec), 3);

    /* Insert in middle */
    int *pm = vector_insert(vec, (char *)vector_begin(vec) + sizeof(int), &c);
    cr_assert_not_null(pm);
    cr_assert_eq(*pm, c);
    cr_assert_eq(vector_size(vec), 4);

    /* Force exact capacity then insert to trigger reallocation */
    cr_assert(vector_shrink_to_fit(vec));
    cr_assert_eq(vector_capacity(vec), 4);
    size_t mid_idx = 2;
    int *pd = vector_insert(vec, (char *)vector_begin(vec) + mid_idx * sizeof(int), &d);
    cr_assert_not_null(pd);
    cr_assert_eq(*pd, d);
    cr_assert_eq(pd, vector_get(vec, mid_idx));
    cr_assert_eq(vector_size(vec), 5);
    cr_assert(vector_capacity(vec) >= 5);

    int expected[] = {20, 30, 40, 10, 50};
    for (size_t i = 0; i < 5; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), expected[i]);
    }
}

Test(vector, emplace_and_emplace_back_zero_init) {
    /* Emplace into empty */
    int *p0 = vector_emplace(vec, vector_begin(vec));
    cr_assert_not_null(p0);
    cr_assert_eq(*p0, 0);
    *p0 = 100;

    /* Emplace_back forcing growth */
    for (int i = 1; i <= 10; i++) {
        int *slot = vector_emplace_back(vec);
        cr_assert_not_null(slot);
        cr_assert_eq(*slot, 0);
        *slot = 100 + i;
    }
    cr_assert_eq(vector_size(vec), 11);

    /* Dirty capacity with sentinel values, then pop/erase/clear and re-emplace */
    int sentinel = 0x12345678;
    for (int i = 0; i < 5; i++) {
        cr_assert_not_null(vector_push_back(vec, &sentinel));
    }
    for (int i = 0; i < 5; i++) {
        vector_pop_back(vec);
    }

    /* Emplace_back without assigning -> verify zero-init -> immediately pop_back */
    int *unassigned_back = vector_emplace_back(vec);
    cr_assert_not_null(unassigned_back);
    cr_assert_eq(*unassigned_back, 0);
    vector_pop_back(vec);
    cr_assert_eq(vector_size(vec), 11);

    /* Emplace at front/mid/end without assigning -> immediately erase */
    int *uf = vector_emplace(vec, vector_begin(vec));
    cr_assert_not_null(uf);
    cr_assert_eq(*uf, 0);
    cr_assert_eq(vector_erase(vec, uf), vector_begin(vec));

    void *mid = (char *)vector_begin(vec) + 5 * sizeof(int);
    int *um = vector_emplace(vec, mid);
    cr_assert_not_null(um);
    cr_assert_eq(*um, 0);
    vector_erase(vec, um);

    int *ue = vector_emplace(vec, vector_end(vec));
    cr_assert_not_null(ue);
    cr_assert_eq(*ue, 0);
    cr_assert_eq(vector_erase(vec, ue), vector_end(vec));

    /* Verify original elements untouched */
    for (int i = 0; i <= 10; i++) {
        cr_assert_eq(*(int *)vector_get(vec, (size_t)i), 100 + i);
    }

    /* Force realloc via emplace at front */
    cr_assert(vector_shrink_to_fit(vec));
    int *realloc_pos = vector_emplace(vec, vector_begin(vec));
    cr_assert_not_null(realloc_pos);
    cr_assert_eq(*realloc_pos, 0);
    cr_assert_eq(realloc_pos, vector_begin(vec));
    *realloc_pos = 99;
    cr_assert_eq(*(int *)vector_get(vec, 0), 99);
    cr_assert_eq(*(int *)vector_get(vec, 1), 100);
}

Test(vector, erase_and_erase_interval) {
    /* Erase interval on empty vector */
    cr_assert_eq(vector_erase_interval(vec, vector_begin(vec), vector_end(vec)), vector_end(vec));
    cr_assert(vector_empty(vec));

    /* Single element erase -> empty */
    int x = 42;
    vector_push_back(vec, &x);
    void *next = vector_erase(vec, vector_begin(vec));
    cr_assert_eq(next, vector_end(vec));
    cr_assert(vector_empty(vec));

    /* Populate [0, 1, 2, 3, 4, 5, 6, 7, 8, 9] */
    for (int i = 0; i < 10; i++) {
        vector_push_back(vec, &i);
    }

    /* Empty intervals at begin, mid, end */
    cr_assert_eq(vector_erase_interval(vec, vector_begin(vec), vector_begin(vec)), vector_begin(vec));
    void *mid = (char *)vector_begin(vec) + 4 * sizeof(int);
    cr_assert_eq(vector_erase_interval(vec, mid, mid), mid);
    cr_assert_eq(vector_erase_interval(vec, vector_end(vec), vector_end(vec)), vector_end(vec));
    cr_assert_eq(vector_size(vec), 10);

    /* Erase front, back, middle */
    next = vector_erase(vec, vector_begin(vec));
    cr_assert_eq(next, vector_begin(vec));
    cr_assert_eq(*(int *)next, 1);

    next = vector_erase(vec, vector_back(vec));
    cr_assert_eq(next, vector_end(vec));
    cr_assert_eq(*(int *)vector_back(vec), 8);

    next = vector_erase(vec, (char *)vector_begin(vec) + 3 * sizeof(int)); /* removes 4 */
    cr_assert_eq(*(int *)next, 5);
    /* Remaining: [1, 2, 3, 5, 6, 7, 8] */
    cr_assert_eq(vector_size(vec), 7);

    /* Erase middle interval [2, 3, 5] -> indices [1, 4) */
    void *first = (char *)vector_begin(vec) + 1 * sizeof(int);
    void *last = (char *)vector_begin(vec) + 4 * sizeof(int);
    next = vector_erase_interval(vec, first, last);
    cr_assert_eq(next, first);
    cr_assert_eq(*(int *)next, 6);
    /* Remaining: [1, 6, 7, 8] */
    cr_assert_eq(vector_size(vec), 4);

    /* Erase tail interval [7, 8] -> indices [2, 4) */
    first = (char *)vector_begin(vec) + 2 * sizeof(int);
    next = vector_erase_interval(vec, first, vector_end(vec));
    cr_assert_eq(next, vector_end(vec));
    /* Remaining: [1, 6] */
    cr_assert_eq(vector_size(vec), 2);
    cr_assert_eq(*(int *)vector_get(vec, 0), 1);
    cr_assert_eq(*(int *)vector_get(vec, 1), 6);

    /* Erase all via interval [begin, end) */
    next = vector_erase_interval(vec, vector_begin(vec), vector_end(vec));
    cr_assert_eq(next, vector_end(vec));
    cr_assert(vector_empty(vec));

    /* Loop erase using returned iterator (remove all even numbers) */
    for (int i = 0; i < 8; i++) {
        vector_push_back(vec, &i);
    }
    void *it = vector_begin(vec);
    while (it != vector_end(vec)) {
        if (*(int *)it % 2 == 0) {
            it = vector_erase(vec, it);
        } else {
            it = (char *)it + sizeof(int);
        }
    }
    cr_assert_eq(vector_size(vec), 4);
    int odds[] = {1, 3, 5, 7};
    for (size_t i = 0; i < 4; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), odds[i]);
    }
}

Test(vector, get_at_set_iter_set) {
    for (int i = 0; i < 5; i++) {
        int val = i + 1;
        vector_push_back(vec, &val);
    }

    int v10 = 10, v20 = 20, v30 = 30, v40 = 40, v50 = 50;
    vector_set(vec, 0, &v10);
    vector_set(vec, 2, &v30);
    vector_set(vec, 3, &v50);

    vector_iter_set(vec, (char *)vector_begin(vec) + 1 * sizeof(int), &v20);
    vector_iter_set(vec, vector_back(vec), &v40);

    int expected[] = {10, 20, 30, 50, 40};
    for (size_t i = 0; i < 5; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), expected[i]);
        cr_assert_eq(*(int *)vector_at(vec, i), expected[i]);
    }
    cr_assert_null(vector_at(vec, 5));
    cr_assert_null(vector_at(vec, 100));

    /* In-place mutation via pointers */
    *(int *)vector_front(vec) = 11;
    *(int *)vector_back(vec) = 44;
    *(int *)vector_at(vec, 2) = 33;
    *(int *)vector_get(vec, 1) = 22;
    cr_assert_eq(*(int *)vector_get(vec, 0), 11);
    cr_assert_eq(*(int *)vector_get(vec, 1), 22);
    cr_assert_eq(*(int *)vector_get(vec, 2), 33);
    cr_assert_eq(*(int *)vector_get(vec, 4), 44);
}

Test(vector, resize_reserve_shrink_to_fit) {
    /* Shrink_to_fit on empty capacity == 0 */
    cr_assert(vector_shrink_to_fit(vec));
    cr_assert_eq(vector_capacity(vec), 0);

    /* Reserve 0 on empty */
    cr_assert(vector_reserve(vec, 0));

    /* Reserve > 0 on empty, then shrink_to_fit on empty with capacity > 0 */
    cr_assert(vector_reserve(vec, 10));
    cr_assert(vector_capacity(vec) >= 10);
    cr_assert(vector_empty(vec));
    cr_assert(vector_shrink_to_fit(vec));
    cr_assert_eq(vector_capacity(vec), 0);

    /* Resize 0 on empty */
    cr_assert(vector_resize(vec, 0));
    cr_assert_eq(vector_size(vec), 0);

    /* Resize grow from empty */
    cr_assert(vector_resize(vec, 5));
    cr_assert_eq(vector_size(vec), 5);
    for (size_t i = 0; i < 5; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), 0);
        int v = (int)(i + 1) * 100;
        vector_set(vec, i, &v);
    }

    /* Resize same size (no-op) */
    cr_assert(vector_resize(vec, 5));
    cr_assert_eq(vector_size(vec), 5);
    cr_assert_eq(*(int *)vector_get(vec, 4), 500);

    /* Reserve smaller/equal is no-op and preserves data pointer */
    void *data_before = vector_data(vec);
    size_t cap_before = vector_capacity(vec);
    cr_assert(vector_reserve(vec, 2));
    cr_assert_eq(vector_data(vec), data_before);
    cr_assert_eq(vector_capacity(vec), cap_before);

    /* Reserve larger reallocates and preserves elements */
    cr_assert(vector_reserve(vec, cap_before + 20));
    cr_assert(vector_capacity(vec) >= cap_before + 20);
    for (size_t i = 0; i < 5; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), (int)(i + 1) * 100);
    }

    /* Shrink via resize -> grow within capacity -> verify zero-init over shrunk slots */
    cr_assert(vector_resize(vec, 2));
    cr_assert_eq(vector_size(vec), 2);
    cr_assert(vector_resize(vec, 6));
    cr_assert_eq(vector_size(vec), 6);
    cr_assert_eq(*(int *)vector_get(vec, 0), 100);
    cr_assert_eq(*(int *)vector_get(vec, 1), 200);
    for (size_t i = 2; i < 6; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), 0);
    }

    /* Resize grow beyond capacity */
    size_t big = vector_capacity(vec) + 15;
    cr_assert(vector_resize(vec, big));
    cr_assert_eq(vector_size(vec), big);
    cr_assert_eq(*(int *)vector_get(vec, 0), 100);
    cr_assert_eq(*(int *)vector_get(vec, 1), 200);
    for (size_t i = 2; i < big; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), 0);
    }

    /* Shrink_to_fit on size < capacity, then shrink_to_fit on size == capacity */
    cr_assert(vector_resize(vec, 3));
    cr_assert(vector_shrink_to_fit(vec));
    cr_assert_eq(vector_capacity(vec), 3);
    cr_assert(vector_shrink_to_fit(vec));
    cr_assert_eq(vector_capacity(vec), 3);

    /* Push after shrink_to_fit when size == capacity */
    int extra = 777;
    cr_assert_not_null(vector_push_back(vec, &extra));
    cr_assert_eq(vector_size(vec), 4);
    cr_assert_eq(*(int *)vector_back(vec), 777);

    /* Resize down to 0 */
    cr_assert(vector_resize(vec, 0));
    cr_assert(vector_empty(vec));
}

Test(vector, assign_and_clear) {
    int v1 = 11, v2 = 22, v3 = 33;

    /* Assign 0 on empty */
    cr_assert(vector_assign(vec, 0, &v1));
    cr_assert(vector_empty(vec));

    /* Clear on empty (cap == 0) */
    vector_clear(vec);
    cr_assert(vector_empty(vec));

    /* Assign > capacity */
    cr_assert(vector_assign(vec, 8, &v1));
    cr_assert_eq(vector_size(vec), 8);
    for (size_t i = 0; i < 8; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), v1);
    }

    /* Assign < size */
    cr_assert(vector_assign(vec, 3, &v2));
    cr_assert_eq(vector_size(vec), 3);
    for (size_t i = 0; i < 3; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), v2);
    }

    /* Assign == size */
    cr_assert(vector_assign(vec, 3, &v3));
    cr_assert_eq(vector_size(vec), 3);
    for (size_t i = 0; i < 3; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), v3);
    }

    /* Assign > size && <= capacity */
    cr_assert(vector_assign(vec, 6, &v1));
    cr_assert_eq(vector_size(vec), 6);
    for (size_t i = 0; i < 6; i++) {
        cr_assert_eq(*(int *)vector_get(vec, i), v1);
    }

    /* Clear preserves capacity, repeated clear is safe */
    size_t cap = vector_capacity(vec);
    vector_clear(vec);
    cr_assert(vector_empty(vec));
    cr_assert_eq(vector_capacity(vec), cap);
    vector_clear(vec);
    cr_assert(vector_empty(vec));

    /* Assign after clear */
    cr_assert(vector_assign(vec, 4, &v2));
    cr_assert_eq(vector_size(vec), 4);

    /* Assign 0 on non-empty */
    cr_assert(vector_assign(vec, 0, &v2));
    cr_assert(vector_empty(vec));
}

/* Exhaustive pairwise operation matrix for int vector */
enum IntOp {
    IOP_PUSH_BACK = 0,
    IOP_EMPLACE_BACK_ASSIGN,
    IOP_EMPLACE_BACK_UNASSIGNED,
    IOP_INSERT_FRONT,
    IOP_INSERT_MID,
    IOP_INSERT_END,
    IOP_EMPLACE_FRONT_UNASSIGNED,
    IOP_EMPLACE_MID_UNASSIGNED,
    IOP_EMPLACE_END_UNASSIGNED,
    IOP_POP_BACK,
    IOP_ERASE_FRONT,
    IOP_ERASE_BACK,
    IOP_ERASE_INTERVAL,
    IOP_SET,
    IOP_ITER_SET,
    IOP_RESIZE_GROW,
    IOP_RESIZE_SHRINK,
    IOP_RESERVE,
    IOP_SHRINK_TO_FIT,
    IOP_ASSIGN,
    IOP_CLEAR,
    IOP_COUNT
};

struct ShadowIntVec {
    int data[128];
    size_t size;
};

static void assert_int_shadow(const struct Vector *v, const struct ShadowIntVec *s) {
    cr_assert_eq(vector_size(v), s->size);
    cr_assert_eq(vector_empty(v), s->size == 0);
    cr_assert(vector_capacity(v) >= s->size);
    cr_assert_eq((char *)vector_end(v), (char *)vector_begin(v) + s->size * sizeof(int));
    cr_assert_null(vector_at(v, s->size));

    if (s->size == 0) {
        cr_assert_eq(vector_begin(v), vector_end(v));
        cr_assert_null(vector_at(v, 0));
    } else {
        cr_assert_not_null(vector_data(v));
        cr_assert_eq(vector_front(v), vector_begin(v));
        cr_assert_eq(*(int *)vector_front(v), s->data[0]);
        cr_assert_eq(*(int *)vector_back(v), s->data[s->size - 1]);
        for (size_t i = 0; i < s->size; i++) {
            cr_assert_eq(*(int *)vector_get(v, i), s->data[i]);
            cr_assert_eq(*(int *)vector_at(v, i), s->data[i]);
        }
    }
}

static void apply_int_op(struct Vector *v, struct ShadowIntVec *s, enum IntOp op, int seed) {
    switch (op) {
        case IOP_PUSH_BACK: {
            int val = seed;
            int *p = vector_push_back(v, &val);
            cr_assert_not_null(p);
            cr_assert_eq(*p, val);
            s->data[s->size++] = val;
            break;
        }
        case IOP_EMPLACE_BACK_ASSIGN: {
            int *p = vector_emplace_back(v);
            cr_assert_not_null(p);
            cr_assert_eq(*p, 0);
            *p = seed;
            s->data[s->size++] = seed;
            break;
        }
        case IOP_EMPLACE_BACK_UNASSIGNED: {
            int *p = vector_emplace_back(v);
            cr_assert_not_null(p);
            cr_assert_eq(*p, 0);
            s->data[s->size++] = 0;
            break;
        }
        case IOP_INSERT_FRONT: {
            int val = seed;
            int *p = vector_insert(v, vector_begin(v), &val);
            cr_assert_not_null(p);
            cr_assert_eq(*p, val);
            memmove(&s->data[1], &s->data[0], s->size * sizeof(int));
            s->data[0] = val;
            s->size++;
            break;
        }
        case IOP_INSERT_MID: {
            size_t idx = s->size / 2;
            int val = seed;
            void *pos = (char *)vector_begin(v) + idx * sizeof(int);
            int *p = vector_insert(v, pos, &val);
            cr_assert_not_null(p);
            cr_assert_eq(*p, val);
            memmove(&s->data[idx + 1], &s->data[idx], (s->size - idx) * sizeof(int));
            s->data[idx] = val;
            s->size++;
            break;
        }
        case IOP_INSERT_END: {
            int val = seed;
            int *p = vector_insert(v, vector_end(v), &val);
            cr_assert_not_null(p);
            cr_assert_eq(*p, val);
            s->data[s->size++] = val;
            break;
        }
        case IOP_EMPLACE_FRONT_UNASSIGNED: {
            int *p = vector_emplace(v, vector_begin(v));
            cr_assert_not_null(p);
            cr_assert_eq(*p, 0);
            memmove(&s->data[1], &s->data[0], s->size * sizeof(int));
            s->data[0] = 0;
            s->size++;
            break;
        }
        case IOP_EMPLACE_MID_UNASSIGNED: {
            size_t idx = s->size / 2;
            void *pos = (char *)vector_begin(v) + idx * sizeof(int);
            int *p = vector_emplace(v, pos);
            cr_assert_not_null(p);
            cr_assert_eq(*p, 0);
            memmove(&s->data[idx + 1], &s->data[idx], (s->size - idx) * sizeof(int));
            s->data[idx] = 0;
            s->size++;
            break;
        }
        case IOP_EMPLACE_END_UNASSIGNED: {
            int *p = vector_emplace(v, vector_end(v));
            cr_assert_not_null(p);
            cr_assert_eq(*p, 0);
            s->data[s->size++] = 0;
            break;
        }
        case IOP_POP_BACK: {
            if (s->size > 0) {
                vector_pop_back(v);
                s->size--;
            }
            break;
        }
        case IOP_ERASE_FRONT: {
            if (s->size > 0) {
                void *next = vector_erase(v, vector_begin(v));
                cr_assert_eq(next, vector_begin(v));
                memmove(&s->data[0], &s->data[1], (s->size - 1) * sizeof(int));
                s->size--;
            }
            break;
        }
        case IOP_ERASE_BACK: {
            if (s->size > 0) {
                void *next = vector_erase(v, vector_back(v));
                cr_assert_eq(next, vector_end(v));
                s->size--;
            }
            break;
        }
        case IOP_ERASE_INTERVAL: {
            if (s->size >= 3) {
                size_t first_idx = 1;
                size_t last_idx = s->size - 1;
                void *first = (char *)vector_begin(v) + first_idx * sizeof(int);
                void *last = (char *)vector_begin(v) + last_idx * sizeof(int);
                void *next = vector_erase_interval(v, first, last);
                cr_assert_eq(next, (char *)vector_begin(v) + first_idx * sizeof(int));
                memmove(&s->data[first_idx], &s->data[last_idx], (s->size - last_idx) * sizeof(int));
                s->size -= (last_idx - first_idx);
            } else if (s->size > 0) {
                void *next = vector_erase_interval(v, vector_begin(v), vector_end(v));
                cr_assert_eq(next, vector_end(v));
                s->size = 0;
            } else {
                void *next = vector_erase_interval(v, vector_begin(v), vector_end(v));
                cr_assert_eq(next, vector_end(v));
            }
            break;
        }
        case IOP_SET: {
            if (s->size > 0) {
                size_t idx = s->size / 2;
                vector_set(v, idx, &seed);
                s->data[idx] = seed;
            }
            break;
        }
        case IOP_ITER_SET: {
            if (s->size > 0) {
                size_t idx = s->size - 1;
                vector_iter_set(v, (char *)vector_begin(v) + idx * sizeof(int), &seed);
                s->data[idx] = seed;
            }
            break;
        }
        case IOP_RESIZE_GROW: {
            size_t new_sz = s->size + 3;
            cr_assert(vector_resize(v, new_sz));
            for (size_t i = s->size; i < new_sz; i++) {
                s->data[i] = 0;
            }
            s->size = new_sz;
            break;
        }
        case IOP_RESIZE_SHRINK: {
            size_t new_sz = (s->size > 0) ? (s->size - 1) : 0;
            cr_assert(vector_resize(v, new_sz));
            s->size = new_sz;
            break;
        }
        case IOP_RESERVE: {
            cr_assert(vector_reserve(v, vector_capacity(v) + 4));
            break;
        }
        case IOP_SHRINK_TO_FIT: {
            cr_assert(vector_shrink_to_fit(v));
            cr_assert_eq(vector_capacity(v), s->size);
            break;
        }
        case IOP_ASSIGN: {
            size_t n = (size_t)(seed % 5);
            cr_assert(vector_assign(v, n, &seed));
            for (size_t i = 0; i < n; i++) {
                s->data[i] = seed;
            }
            s->size = n;
            break;
        }
        case IOP_CLEAR: {
            vector_clear(v);
            s->size = 0;
            break;
        }
        case IOP_COUNT:
            break;
    }
}

Test(vector, pairwise_operation_permutations) {
    for (int init_mode = 0; init_mode < 2; init_mode++) {
        for (int opA = 0; opA < IOP_COUNT; opA++) {
            for (int opB = 0; opB < IOP_COUNT; opB++) {
                struct Vector *v = new_vector(sizeof(int), NULL);
                cr_assert_not_null(v);
                struct ShadowIntVec s = {.size = 0};

                if (init_mode == 1) {
                    /* Seed initial state and also dirty unused capacity */
                    for (int k = 1; k <= 5; k++) {
                        int val = k * 100;
                        cr_assert_not_null(vector_push_back(v, &val));
                        s.data[s.size++] = val;
                    }
                    vector_pop_back(v);
                    vector_pop_back(v);
                    s.size -= 2;
                }

                apply_int_op(v, &s, (enum IntOp)opA, 700 + opA);
                assert_int_shadow(v, &s);

                apply_int_op(v, &s, (enum IntOp)opB, 900 + opB);
                assert_int_shadow(v, &s);

                free_vector(v);
            }
        }
    }
}

/* ========================================================================= */
/* TestSuite: vector_ptr (int *, free_fn = free_int_ptr)                     */
/* ========================================================================= */

TestSuite(vector_ptr, .init = setup_ptr, .fini = teardown);

Test(vector_ptr, push_pop_clear_resize_assign_free_counts) {
    reset_free_counters();

    /* Push 10 heap pointers */
    for (int i = 0; i < 10; i++) {
        int *p = int_ptr(i);
        cr_assert_not_null(vector_push_back(vec, &p));
    }
    cr_assert_eq(non_null_free_count, 0);

    /* Pop 3 -> 3 freed */
    for (int i = 0; i < 3; i++) {
        vector_pop_back(vec);
    }
    cr_assert_eq(non_null_free_count, 3);
    cr_assert_eq(vector_size(vec), 7);

    /* Resize shrink to 4 -> 3 freed */
    cr_assert(vector_resize(vec, 4));
    cr_assert_eq(non_null_free_count, 6);
    cr_assert_eq(vector_size(vec), 4);

    /* Assign 1 new pointer -> remaining 4 freed */
    int *only = int_ptr(999);
    cr_assert(vector_assign(vec, 1, &only));
    cr_assert_eq(non_null_free_count, 10);
    cr_assert_eq(vector_size(vec), 1);
    cr_assert_eq(**(int **)vector_front(vec), 999);

    /* Clear -> 1 freed */
    vector_clear(vec);
    cr_assert_eq(non_null_free_count, 11);
    cr_assert(vector_empty(vec));

    /* Assign multiple NULLs safely */
    int *null_p = NULL;
    cr_assert(vector_assign(vec, 5, &null_p));
    cr_assert_eq(vector_size(vec), 5);
    for (size_t i = 0; i < 5; i++) {
        cr_assert_null(*(int **)vector_get(vec, i));
    }
    cr_assert_eq(non_null_free_count, 11);

    /* Assign 0 frees/clears all */
    cr_assert(vector_assign(vec, 0, &null_p));
    cr_assert(vector_empty(vec));
    cr_assert_eq(non_null_free_count, 11);
}

Test(vector_ptr, set_iter_set_erase_and_interval_free_old) {
    reset_free_counters();

    for (int i = 0; i < 6; i++) {
        int *p = int_ptr(i * 10);
        cr_assert_not_null(vector_push_back(vec, &p));
    }

    /* set and iter_set must free old elements before assigning */
    int *rep0 = int_ptr(100);
    vector_set(vec, 0, &rep0);
    cr_assert_eq(non_null_free_count, 1);
    cr_assert_eq(**(int **)vector_get(vec, 0), 100);

    int *rep_last = int_ptr(500);
    vector_iter_set(vec, vector_back(vec), &rep_last);
    cr_assert_eq(non_null_free_count, 2);
    cr_assert_eq(**(int **)vector_back(vec), 500);

    /* erase single middle element -> frees 1 */
    void *mid = (char *)vector_begin(vec) + 2 * sizeof(int *);
    void *next = vector_erase(vec, mid);
    cr_assert_eq(next, mid);
    cr_assert_eq(non_null_free_count, 3);
    cr_assert_eq(vector_size(vec), 5);

    /* erase_interval [1, 4) -> frees 3 */
    void *first = (char *)vector_begin(vec) + 1 * sizeof(int *);
    void *last = (char *)vector_begin(vec) + 4 * sizeof(int *);
    next = vector_erase_interval(vec, first, last);
    cr_assert_eq(next, first);
    cr_assert_eq(non_null_free_count, 6);
    cr_assert_eq(vector_size(vec), 2);
    cr_assert_eq(**(int **)vector_get(vec, 0), 100);
    cr_assert_eq(**(int **)vector_get(vec, 1), 500);

    /* teardown() will free remaining 2 */
}

Test(vector_ptr, emplace_and_resize_unassigned_must_not_leave_stale_or_uninit_ptrs) {
    reset_free_counters();

    /* Step 1: Fill capacity with real heap pointers, then pop/erase/clear so buffer holds stale addresses */
    for (int i = 0; i < 12; i++) {
        int *p = int_ptr(i + 1);
        cr_assert_not_null(vector_push_back(vec, &p));
    }
    cr_assert_eq(vector_size(vec), 12);

    /* Pop 6 -> stale pointers would exist in slots [6..11] if not zeroed on reuse */
    for (int i = 0; i < 6; i++) {
        vector_pop_back(vec);
    }
    cr_assert_eq(non_null_free_count, 6);

    /* 1) emplace_back (no assign) -> pop_back */
    int **slot = vector_emplace_back(vec);
    cr_assert_not_null(slot);
    cr_assert_null(*slot);
    vector_pop_back(vec);
    cr_assert_eq(non_null_free_count, 6);

    /* 2) emplace_back (no assign) -> erase */
    slot = vector_emplace_back(vec);
    cr_assert_not_null(slot);
    cr_assert_null(*slot);
    vector_erase(vec, slot);
    cr_assert_eq(non_null_free_count, 6);

    /* 3) emplace (front/mid/end, no assign) -> erase / erase_interval / set / iter_set */
    int **sf = vector_emplace(vec, vector_begin(vec));
    cr_assert_not_null(sf);
    cr_assert_null(*sf);
    vector_erase(vec, sf);
    cr_assert_eq(non_null_free_count, 6);

    int **sm = vector_emplace(vec, (char *)vector_begin(vec) + 3 * sizeof(int *));
    cr_assert_not_null(sm);
    cr_assert_null(*sm);
    int *p_set = int_ptr(777);
    vector_set(vec, 3, &p_set); /* freeing NULL slot must not double-free or invalid-free */
    cr_assert_eq(non_null_free_count, 6);
    cr_assert_eq(**(int **)vector_get(vec, 3), 777);

    int **se = vector_emplace(vec, vector_end(vec));
    cr_assert_not_null(se);
    cr_assert_null(*se);
    int *p_iset = int_ptr(888);
    vector_iter_set(vec, vector_back(vec), &p_iset);
    cr_assert_eq(non_null_free_count, 6);
    cr_assert_eq(**(int **)vector_back(vec), 888);

    /* 4) emplace multiple unassigned -> erase_interval across them */
    cr_assert_null(*(int **)vector_emplace_back(vec));
    cr_assert_null(*(int **)vector_emplace_back(vec));
    cr_assert_null(*(int **)vector_emplace_back(vec));
    size_t sz = vector_size(vec);
    void *tail_start = (char *)vector_begin(vec) + (sz - 3) * sizeof(int *);
    vector_erase_interval(vec, tail_start, vector_end(vec));
    cr_assert_eq(non_null_free_count, 6);

    /* 5) resize grow (into stale capacity & beyond capacity) -> shrink / pop / set / clear */
    size_t prev_sz = vector_size(vec);
    cr_assert(vector_resize(vec, prev_sz + 10));
    for (size_t i = prev_sz; i < prev_sz + 10; i++) {
        cr_assert_null(*(int **)vector_get(vec, i));
    }
    vector_pop_back(vec);
    cr_assert(vector_resize(vec, prev_sz + 2));
    int *p_grow_set = int_ptr(999);
    vector_set(vec, prev_sz, &p_grow_set);
    cr_assert_eq(non_null_free_count, 6);

    /* Clear remaining 9 allocated pointers + 1 NULL slot */
    vector_clear(vec);
    cr_assert_eq(non_null_free_count, 15);
    cr_assert(vector_empty(vec));

    /* 6) After clear (capacity still > 0 with stale memory), emplace & resize -> clear */
    cr_assert_null(*(int **)vector_emplace_back(vec));
    cr_assert_null(*(int **)vector_emplace(vec, vector_begin(vec)));
    cr_assert(vector_resize(vec, 6));
    for (size_t i = 0; i < 6; i++) {
        cr_assert_null(*(int **)vector_get(vec, i));
    }
    vector_clear(vec);
    cr_assert_eq(non_null_free_count, 15);
}

/* Exhaustive pairwise operation matrix for pointer vector with destructor */
struct ShadowPtrVec {
    bool has_ptr[128];
    int val[128];
    size_t size;
    size_t alloc_count;
};

static size_t shadow_ptr_alive(const struct ShadowPtrVec *s) {
    size_t alive = 0;
    for (size_t i = 0; i < s->size; i++) {
        if (s->has_ptr[i]) {
            alive++;
        }
    }
    return alive;
}

static void assert_ptr_shadow(const struct Vector *v, const struct ShadowPtrVec *s) {
    cr_assert_eq(vector_size(v), s->size);
    cr_assert_eq(vector_empty(v), s->size == 0);
    cr_assert(vector_capacity(v) >= s->size);
    cr_assert_eq(non_null_free_count + shadow_ptr_alive(s), s->alloc_count);

    for (size_t i = 0; i < s->size; i++) {
        int *elem = *(int **)vector_get(v, i);
        if (s->has_ptr[i]) {
            cr_assert_not_null(elem);
            cr_assert_eq(*elem, s->val[i]);
        } else {
            cr_assert_null(elem);
        }
    }
}

static void apply_ptr_op(struct Vector *v, struct ShadowPtrVec *s, enum IntOp op, int seed) {
    switch (op) {
        case IOP_PUSH_BACK: {
            int *p = int_ptr(seed);
            s->alloc_count++;
            cr_assert_not_null(vector_push_back(v, &p));
            s->has_ptr[s->size] = true;
            s->val[s->size] = seed;
            s->size++;
            break;
        }
        case IOP_EMPLACE_BACK_ASSIGN: {
            int **slot = vector_emplace_back(v);
            cr_assert_not_null(slot);
            cr_assert_null(*slot);
            *slot = int_ptr(seed);
            s->alloc_count++;
            s->has_ptr[s->size] = true;
            s->val[s->size] = seed;
            s->size++;
            break;
        }
        case IOP_EMPLACE_BACK_UNASSIGNED: {
            int **slot = vector_emplace_back(v);
            cr_assert_not_null(slot);
            cr_assert_null(*slot);
            s->has_ptr[s->size] = false;
            s->val[s->size] = 0;
            s->size++;
            break;
        }
        case IOP_INSERT_FRONT: {
            int *p = int_ptr(seed);
            s->alloc_count++;
            cr_assert_not_null(vector_insert(v, vector_begin(v), &p));
            memmove(&s->has_ptr[1], &s->has_ptr[0], s->size * sizeof(bool));
            memmove(&s->val[1], &s->val[0], s->size * sizeof(int));
            s->has_ptr[0] = true;
            s->val[0] = seed;
            s->size++;
            break;
        }
        case IOP_INSERT_MID: {
            size_t idx = s->size / 2;
            int *p = int_ptr(seed);
            s->alloc_count++;
            void *pos = (char *)vector_begin(v) + idx * sizeof(int *);
            cr_assert_not_null(vector_insert(v, pos, &p));
            memmove(&s->has_ptr[idx + 1], &s->has_ptr[idx], (s->size - idx) * sizeof(bool));
            memmove(&s->val[idx + 1], &s->val[idx], (s->size - idx) * sizeof(int));
            s->has_ptr[idx] = true;
            s->val[idx] = seed;
            s->size++;
            break;
        }
        case IOP_INSERT_END: {
            int *p = int_ptr(seed);
            s->alloc_count++;
            cr_assert_not_null(vector_insert(v, vector_end(v), &p));
            s->has_ptr[s->size] = true;
            s->val[s->size] = seed;
            s->size++;
            break;
        }
        case IOP_EMPLACE_FRONT_UNASSIGNED: {
            int **slot = vector_emplace(v, vector_begin(v));
            cr_assert_not_null(slot);
            cr_assert_null(*slot);
            memmove(&s->has_ptr[1], &s->has_ptr[0], s->size * sizeof(bool));
            memmove(&s->val[1], &s->val[0], s->size * sizeof(int));
            s->has_ptr[0] = false;
            s->val[0] = 0;
            s->size++;
            break;
        }
        case IOP_EMPLACE_MID_UNASSIGNED: {
            size_t idx = s->size / 2;
            void *pos = (char *)vector_begin(v) + idx * sizeof(int *);
            int **slot = vector_emplace(v, pos);
            cr_assert_not_null(slot);
            cr_assert_null(*slot);
            memmove(&s->has_ptr[idx + 1], &s->has_ptr[idx], (s->size - idx) * sizeof(bool));
            memmove(&s->val[idx + 1], &s->val[idx], (s->size - idx) * sizeof(int));
            s->has_ptr[idx] = false;
            s->val[idx] = 0;
            s->size++;
            break;
        }
        case IOP_EMPLACE_END_UNASSIGNED: {
            int **slot = vector_emplace(v, vector_end(v));
            cr_assert_not_null(slot);
            cr_assert_null(*slot);
            s->has_ptr[s->size] = false;
            s->val[s->size] = 0;
            s->size++;
            break;
        }
        case IOP_POP_BACK: {
            if (s->size > 0) {
                vector_pop_back(v);
                s->size--;
            }
            break;
        }
        case IOP_ERASE_FRONT: {
            if (s->size > 0) {
                vector_erase(v, vector_begin(v));
                memmove(&s->has_ptr[0], &s->has_ptr[1], (s->size - 1) * sizeof(bool));
                memmove(&s->val[0], &s->val[1], (s->size - 1) * sizeof(int));
                s->size--;
            }
            break;
        }
        case IOP_ERASE_BACK: {
            if (s->size > 0) {
                vector_erase(v, vector_back(v));
                s->size--;
            }
            break;
        }
        case IOP_ERASE_INTERVAL: {
            if (s->size >= 3) {
                size_t first_idx = 1;
                size_t last_idx = s->size - 1;
                void *first = (char *)vector_begin(v) + first_idx * sizeof(int *);
                void *last = (char *)vector_begin(v) + last_idx * sizeof(int *);
                vector_erase_interval(v, first, last);
                memmove(&s->has_ptr[first_idx], &s->has_ptr[last_idx], (s->size - last_idx) * sizeof(bool));
                memmove(&s->val[first_idx], &s->val[last_idx], (s->size - last_idx) * sizeof(int));
                s->size -= (last_idx - first_idx);
            } else if (s->size > 0) {
                vector_erase_interval(v, vector_begin(v), vector_end(v));
                s->size = 0;
            } else {
                vector_erase_interval(v, vector_begin(v), vector_end(v));
            }
            break;
        }
        case IOP_SET: {
            if (s->size > 0) {
                size_t idx = s->size / 2;
                int *p = int_ptr(seed);
                s->alloc_count++;
                vector_set(v, idx, &p);
                s->has_ptr[idx] = true;
                s->val[idx] = seed;
            }
            break;
        }
        case IOP_ITER_SET: {
            if (s->size > 0) {
                size_t idx = s->size - 1;
                int *p = int_ptr(seed);
                s->alloc_count++;
                vector_iter_set(v, (char *)vector_begin(v) + idx * sizeof(int *), &p);
                s->has_ptr[idx] = true;
                s->val[idx] = seed;
            }
            break;
        }
        case IOP_RESIZE_GROW: {
            size_t new_sz = s->size + 3;
            cr_assert(vector_resize(v, new_sz));
            for (size_t i = s->size; i < new_sz; i++) {
                s->has_ptr[i] = false;
                s->val[i] = 0;
            }
            s->size = new_sz;
            break;
        }
        case IOP_RESIZE_SHRINK: {
            size_t new_sz = (s->size > 0) ? (s->size - 1) : 0;
            cr_assert(vector_resize(v, new_sz));
            s->size = new_sz;
            break;
        }
        case IOP_RESERVE: {
            cr_assert(vector_reserve(v, vector_capacity(v) + 4));
            break;
        }
        case IOP_SHRINK_TO_FIT: {
            cr_assert(vector_shrink_to_fit(v));
            cr_assert_eq(vector_capacity(v), s->size);
            break;
        }
        case IOP_ASSIGN: {
            size_t n = (size_t)(seed % 4);
            if (n == 1) {
                int *p = int_ptr(seed);
                s->alloc_count++;
                cr_assert(vector_assign(v, 1, &p));
                s->has_ptr[0] = true;
                s->val[0] = seed;
                s->size = 1;
            } else {
                int *null_p = NULL;
                cr_assert(vector_assign(v, n, &null_p));
                for (size_t i = 0; i < n; i++) {
                    s->has_ptr[i] = false;
                    s->val[i] = 0;
                }
                s->size = n;
            }
            break;
        }
        case IOP_CLEAR: {
            vector_clear(v);
            s->size = 0;
            break;
        }
        case IOP_COUNT:
            break;
    }
}

Test(vector_ptr, pairwise_ptr_permutations) {
    for (int init_mode = 0; init_mode < 2; init_mode++) {
        for (int opA = 0; opA < IOP_COUNT; opA++) {
            for (int opB = 0; opB < IOP_COUNT; opB++) {
                reset_free_counters();
                struct Vector *v = new_vector(sizeof(int *), free_int_ptr);
                cr_assert_not_null(v);
                struct ShadowPtrVec s = {.size = 0, .alloc_count = 0};

                if (init_mode == 1) {
                    /* Seed real heap pointers and dirty unused capacity with popped slots */
                    for (int k = 1; k <= 5; k++) {
                        int *p = int_ptr(k * 10);
                        s.alloc_count++;
                        cr_assert_not_null(vector_push_back(v, &p));
                        s.has_ptr[s.size] = true;
                        s.val[s.size] = k * 10;
                        s.size++;
                    }
                    vector_pop_back(v);
                    vector_pop_back(v);
                    s.size -= 2;
                }

                apply_ptr_op(v, &s, (enum IntOp)opA, 100 + opA);
                assert_ptr_shadow(v, &s);

                apply_ptr_op(v, &s, (enum IntOp)opB, 300 + opB);
                assert_ptr_shadow(v, &s);

                /* free_vector must destroy all remaining alive pointers and safely ignore NULLs */
                free_vector(v);
                cr_assert_eq(non_null_free_count, s.alloc_count);
            }
        }
    }
}

/* ========================================================================= */
/* TestSuite: vector_struct (non-power-of-2 / padded struct stride check)    */
/* ========================================================================= */

TestSuite(vector_struct, .init = setup_struct, .fini = teardown);

Test(vector_struct, struct_stride_and_zero_init) {
    struct TestItem a = {.id = 1, .tag = "alpha", .score = 1.5};
    struct TestItem b = {.id = 2, .tag = "beta", .score = 2.5};
    struct TestItem c = {.id = 3, .tag = "gamma", .score = 3.5};

    cr_assert_not_null(vector_push_back(vec, &a));
    cr_assert_not_null(vector_insert(vec, vector_begin(vec), &b));
    cr_assert_not_null(vector_push_back(vec, &c));

    /* Emplace in middle and verify every byte is zero-initialized */
    struct TestItem *emp = vector_emplace(vec, (char *)vector_begin(vec) + sizeof(struct TestItem));
    cr_assert_not_null(emp);
    struct TestItem zeros;
    memset(&zeros, 0, sizeof(zeros));
    cr_assert_eq(memcmp(emp, &zeros, sizeof(struct TestItem)), 0);

    /* Assign through emplaced pointer */
    emp->id = 99;
    snprintf(emp->tag, sizeof(emp->tag), "%s", "emplaced");
    emp->score = 9.25;

    cr_assert_eq(vector_size(vec), 4);
    cr_assert_eq(((struct TestItem *)vector_get(vec, 0))->id, 2);
    cr_assert_str_eq(((struct TestItem *)vector_get(vec, 0))->tag, "beta");
    cr_assert_eq(((struct TestItem *)vector_get(vec, 1))->id, 99);
    cr_assert_str_eq(((struct TestItem *)vector_get(vec, 1))->tag, "emplaced");
    cr_assert_eq(((struct TestItem *)vector_get(vec, 2))->id, 1);
    cr_assert_eq(((struct TestItem *)vector_get(vec, 3))->id, 3);

    /* Erase interval [1, 3) */
    vector_erase_interval(vec,
                          (char *)vector_begin(vec) + sizeof(struct TestItem),
                          (char *)vector_begin(vec) + 3 * sizeof(struct TestItem));
    cr_assert_eq(vector_size(vec), 2);
    cr_assert_eq(((struct TestItem *)vector_front(vec))->id, 2);
    cr_assert_eq(((struct TestItem *)vector_back(vec))->id, 3);

    /* Shrink and resize */
    cr_assert(vector_shrink_to_fit(vec));
    cr_assert_eq(vector_capacity(vec), 2);
    cr_assert(vector_resize(vec, 5));
    for (size_t i = 2; i < 5; i++) {
        cr_assert_eq(memcmp(vector_get(vec, i), &zeros, sizeof(struct TestItem)), 0);
    }

    vector_clear(vec);
    cr_assert(vector_empty(vec));
}

/* ========================================================================= */
/* TestSuite: vector_edge (standalone lifecycle & boundary checks)           */
/* ========================================================================= */

TestSuite(vector_edge);

Test(vector_edge, free_vector_with_mixed_assigned_and_unassigned_slots) {
    reset_free_counters();
    struct Vector *v = new_vector(sizeof(int *), free_int_ptr);
    cr_assert_not_null(v);

    int *p1 = int_ptr(10);
    int *p2 = int_ptr(20);
    cr_assert_not_null(vector_push_back(v, &p1));
    cr_assert_not_null(vector_emplace_back(v)); /* unassigned NULL */
    cr_assert_not_null(vector_push_back(v, &p2));
    cr_assert_not_null(vector_emplace(v, vector_begin(v))); /* unassigned NULL */
    cr_assert(vector_resize(v, 7)); /* unassigned NULL tail */

    cr_assert_eq(non_null_free_count, 0);
    free_vector(v);
    cr_assert_eq(non_null_free_count, 2);
}