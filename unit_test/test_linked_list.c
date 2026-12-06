// Credit: Completed by Gemini based on the original test template manually written by ericshen19555
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_linked_list.c src/data_struct/linked_list.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches && rm -f run_tests *.gcno *.gcda *.gcov
// gcc -std=c11 -Wall -Wextra -g -O0 --coverage -fsanitize=address,undefined -Isrc unit_test/test_linked_list.c src/data_struct/linked_list.c -o run_tests -lcriterion && ./run_tests --verbose -j1 && gcovr -r . --filter 'src/' --exclude-unreachable-branches --html-details "./unit_test/coverage_linked_list.html" --html-title "Linked List Coverage Report" && rm -f run_tests *.gcno *.gcda *.gcov

#include <criterion/criterion.h>
#include <stdlib.h>

#include "data_struct/linked_list.h"

static struct List *lst = NULL;

void setup(void) {
    lst = new_list(sizeof(int), NULL);
    cr_assert_not_null(lst);
}

void free_int_ptr(void *p) {
    free(*(int **)p);
}

void setup_ptr(void) {
    lst = new_list(sizeof(int *), free_int_ptr);
    cr_assert_not_null(lst);
}

void teardown(void) {
    free_list(lst);
}

static int *int_ptr(int v) {
    int *p = malloc(sizeof(int));
    cr_assert_not_null(p);
    *p = v;
    return p;
}

TestSuite(linked_list, .init = setup, .fini = teardown);
TestSuite(linked_list_ptr, .init = setup_ptr, .fini = teardown);

Test(linked_list, new_empty) {
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);
    cr_assert_eq(list_begin(lst), list_end(lst));
}

Test(linked_list, push_front_back) {
    int a = 10, b = 20, c = 30;

    struct ListNode *nb = list_push_back(lst, &b);
    cr_assert_not_null(nb);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(list_size(lst), 1);
    cr_assert_eq(*(int *)list_front(lst), b);
    cr_assert_eq(*(int *)list_back(lst), b);

    struct ListNode *nc = list_push_back(lst, &c);
    cr_assert_not_null(nc);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(*(int *)list_front(lst), b);
    cr_assert_eq(*(int *)list_back(lst), c);

    struct ListNode *na = list_push_front(lst, &a);
    cr_assert_not_null(na);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(*(int *)list_front(lst), a);
    cr_assert_eq(*(int *)list_back(lst), c);
}

Test(linked_list, pop_front_back) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &b);
    list_push_back(lst, &c);
    cr_assert_eq(list_size(lst), 3);

    list_pop_back(lst);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(*(int *)list_front(lst), a);
    cr_assert_eq(*(int *)list_back(lst), b);

    struct ListNode *front_after_pop = list_pop_front(lst);
    cr_assert_eq(*(int *)list_node_data(front_after_pop), b);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(list_size(lst), 1);
    cr_assert_eq(*(int *)list_front(lst), b);
    cr_assert_eq(*(int *)list_back(lst), b);

    list_pop_back(lst);
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);
}

Test(linked_list, insert) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &c);

    struct ListNode *node = list_insert(lst, list_node_prev(list_end(lst)), &b);
    cr_assert_not_null(node);
    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(*(int *)list_node_data(node), b);
    cr_assert_eq(list_node_prev(node), list_begin(lst));
    cr_assert_eq(*(int *)list_node_data(list_node_prev(node)), a);
    cr_assert_eq(list_node_next(node), list_node_prev(list_end(lst)));
    cr_assert_eq(*(int *)list_node_data(list_node_next(node)), c);
}

Test(linked_list, erase) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &b);
    list_push_back(lst, &c);

    struct ListNode *node = list_node_next(list_begin(lst));
    cr_assert_eq(*(int *)list_node_data(node), b);
    struct ListNode *next_node = list_erase(lst, node);
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(*(int *)list_node_data(next_node), c);
    cr_assert_eq(list_node_prev(next_node), list_begin(lst));
    cr_assert_eq(*(int *)list_node_data(list_node_prev(next_node)), a);
}

Test(linked_list, detach) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &b);
    list_push_back(lst, &c);

    struct ListNode *node = list_node_next(list_begin(lst));
    cr_assert_eq(*(int *)list_node_data(node), b);
    struct ListNode *next_node = list_detach(lst, node);
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(*(int *)list_node_data(next_node), c);
    cr_assert_eq(list_node_prev(next_node), list_begin(lst));
    cr_assert_eq(list_node_next(list_begin(lst)), next_node);
}

Test(linked_list, emplace) {
    struct ListNode *nb = list_emplace_back(lst);
    cr_assert_not_null(nb);
    *(int *)list_node_data(nb) = 30;

    struct ListNode *na = list_emplace_front(lst);
    cr_assert_not_null(na);
    *(int *)list_node_data(na) = 10;

    struct ListNode *nm = list_emplace(lst, nb);
    cr_assert_not_null(nm);
    *(int *)list_node_data(nm) = 20;

    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(*(int *)list_front(lst), 10);
    cr_assert_eq(*(int *)list_node_data(list_node_next(list_begin(lst))), 20);
    cr_assert_eq(*(int *)list_back(lst), 30);
}

Test(linked_list, clear) {
    /* Clear empty list */
    list_clear(lst);
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);

    /* Clear non-empty list */
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &b);
    list_push_back(lst, &c);
    cr_assert_eq(list_size(lst), 3);

    list_clear(lst);
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);
    cr_assert_eq(list_begin(lst), list_end(lst));

    /* Usable after clear */
    list_push_back(lst, &a);
    cr_assert_eq(list_size(lst), 1);
    cr_assert_eq(*(int *)list_front(lst), a);
}

Test(linked_list, free_null) {
    free_list(NULL);
}

Test(linked_list_ptr, push_pop_clear) {
    int *a = int_ptr(10), *b = int_ptr(20), *c = int_ptr(30);

    list_push_back(lst, &b);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(list_size(lst), 1);
    cr_assert_eq(**(int **)list_front(lst), 20);
    cr_assert_eq(**(int **)list_back(lst), 20);

    list_push_back(lst, &c);
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(**(int **)list_front(lst), 20);
    cr_assert_eq(**(int **)list_back(lst), 30);

    list_push_front(lst, &a);
    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(**(int **)list_front(lst), 10);
    cr_assert_eq(**(int **)list_back(lst), 30);

    /* Pop triggers free_int_ptr for a and c; b will be freed in teardown */
    list_pop_front(lst);
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(**(int **)list_front(lst), 20);

    list_pop_back(lst);
    cr_assert_eq(list_size(lst), 1);
    cr_assert_eq(**(int **)list_back(lst), 20);
}

Test(linked_list_ptr, insert_erase_detach) {
    int *a = int_ptr(10), *b = int_ptr(20), *c = int_ptr(30), *d = int_ptr(40);
    list_push_back(lst, &a);
    list_push_back(lst, &c);

    struct ListNode *node_b = list_insert(lst, list_node_prev(list_end(lst)), &b);
    cr_assert_not_null(node_b);
    list_push_back(lst, &d);
    cr_assert_eq(list_size(lst), 4);

    /* Erase calls free_int_ptr on b */
    struct ListNode *node_c = list_erase(lst, node_b);
    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(**(int **)list_node_data(node_c), 30);

    /* Detach must NOT call free_int_ptr on c */
    int *detached_c = *(int **)list_node_data(node_c);
    struct ListNode *node_d = list_detach(lst, node_c);
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(**(int **)list_node_data(node_d), 40);
    cr_assert_eq(*detached_c, 30);
    free(detached_c);

    list_clear(lst);
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);
}

Test(linked_list_ptr, emplace) {
    struct ListNode *n_back = list_emplace_back(lst);
    cr_assert_not_null(n_back);
    *(int **)list_node_data(n_back) = int_ptr(300);

    struct ListNode *n_front = list_emplace_front(lst);
    cr_assert_not_null(n_front);
    *(int **)list_node_data(n_front) = int_ptr(100);

    struct ListNode *n_mid = list_emplace(lst, n_back);
    cr_assert_not_null(n_mid);
    *(int **)list_node_data(n_mid) = int_ptr(200);

    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(**(int **)list_front(lst), 100);
    cr_assert_eq(**(int **)list_node_data(list_node_next(list_begin(lst))), 200);
    cr_assert_eq(**(int **)list_back(lst), 300);
}

Test(linked_list_ptr, emplace_noinit_erase) {
    struct ListNode *n_back = list_emplace_back(lst);
    cr_assert_not_null(n_back);
    list_erase(lst, n_back);
    cr_assert_eq(list_size(lst), 0);
}

Test(linked_list, splice_cross_list) {
    struct List *src = new_list(sizeof(int), NULL);
    cr_assert_not_null(src);

    int a = 10, b = 20, c = 30, d = 40;
    list_push_back(src, &a);
    list_push_back(src, &b);
    list_push_back(src, &c);
    list_push_back(src, &d);

    /* Splice into empty dst (src middle -> dst end) */
    struct ListNode *nb = list_node_next(list_begin(src));
    list_splice(lst, list_end(lst), src, nb);
    cr_assert_eq(list_size(lst), 1);
    cr_assert_eq(list_size(src), 3);
    cr_assert_eq(*(int *)list_front(lst), 20);
    cr_assert_eq(*(int *)list_back(lst), 20);

    /* Splice src front -> dst front */
    list_splice(lst, list_begin(lst), src, list_begin(src));
    cr_assert_eq(list_size(lst), 2);
    cr_assert_eq(list_size(src), 2);
    cr_assert_eq(*(int *)list_front(lst), 10);
    cr_assert_eq(*(int *)list_back(lst), 20);

    /* Splice src back -> dst back */
    list_splice(lst, list_end(lst), src, list_node_prev(list_end(src)));
    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(list_size(src), 1);
    cr_assert_eq(*(int *)list_back(lst), 40);

    /* Splice last remaining element from src -> dst middle (leaving src empty) */
    struct ListNode *n40 = list_node_prev(list_end(lst));
    list_splice(lst, n40, src, list_begin(src));
    cr_assert(list_empty(src));
    cr_assert_eq(list_size(src), 0);
    cr_assert_eq(list_begin(src), list_end(src));
    cr_assert_eq(list_size(lst), 4);

    int expected[] = {10, 20, 30, 40};
    struct ListNode *cur = list_begin(lst);
    for (size_t i = 0; i < 4; ++i) {
        cr_assert_neq(cur, list_end(lst));
        cr_assert_eq(*(int *)list_node_data(cur), expected[i]);
        cur = list_node_next(cur);
    }
    cr_assert_eq(cur, list_end(lst));

    free_list(src);
}

Test(linked_list, splice_same_list) {
    int a = 1, b = 2, c = 3, d = 4;
    struct ListNode *n1 = list_push_back(lst, &a);
    struct ListNode *n2 = list_push_back(lst, &b);
    struct ListNode *n3 = list_push_back(lst, &c);
    struct ListNode *n4 = list_push_back(lst, &d);

    /* No-op: node == next_node */
    list_splice(lst, n2, lst, n2);
    cr_assert_eq(list_size(lst), 4);
    cr_assert_eq(list_node_next(n1), n2);

    /* No-op: node already immediately precedes next_node */
    list_splice(lst, n3, lst, n2);
    cr_assert_eq(list_size(lst), 4);
    cr_assert_eq(list_node_next(n2), n3);

    /* Move front to back: [1, 2, 3, 4] -> [2, 3, 4, 1] */
    list_splice(lst, list_end(lst), lst, n1);
    cr_assert_eq(*(int *)list_front(lst), 2);
    cr_assert_eq(*(int *)list_back(lst), 1);

    /* Move back to front: [2, 3, 4, 1] -> [1, 2, 3, 4] */
    list_splice(lst, list_begin(lst), lst, n1);
    cr_assert_eq(*(int *)list_front(lst), 1);
    cr_assert_eq(*(int *)list_back(lst), 4);

    /* Move middle backward: [1, 2, 3, 4] -> [1, 3, 2, 4] */
    list_splice(lst, n2, lst, n3);
    cr_assert_eq(list_node_next(n1), n3);
    cr_assert_eq(list_node_next(n3), n2);
    cr_assert_eq(list_node_next(n2), n4);
    cr_assert_eq(list_size(lst), 4);
}

Test(linked_list_ptr, splice_ownership) {
    struct List *src = new_list(sizeof(int *), free_int_ptr);
    cr_assert_not_null(src);

    int *a = int_ptr(100), *b = int_ptr(200), *c = int_ptr(300);
    list_push_back(src, &a);
    list_push_back(src, &b);
    list_push_back(lst, &c);

    list_splice(lst, list_begin(lst), src, list_begin(src));
    list_splice(lst, list_end(lst), src, list_begin(src));

    /* Freeing empty src must not free spliced elements now owned by lst */
    free_list(src);

    cr_assert_eq(list_size(lst), 3);
    cr_assert_eq(**(int **)list_front(lst), 100);
    cr_assert_eq(**(int **)list_node_data(list_node_next(list_begin(lst))), 300);
    cr_assert_eq(**(int **)list_back(lst), 200);
}

Test(linked_list, boundary_operations) {
    int a = 1, b = 2, c = 3, d = 4;

    /* Single-element pop_front -> empty */
    list_push_back(lst, &a);
    cr_assert_eq(list_pop_front(lst), list_end(lst));
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);

    /* Single-element pop_back -> empty */
    list_push_front(lst, &b);
    list_pop_back(lst);
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);

    /* Single-element erase -> empty */
    struct ListNode *nc = list_push_back(lst, &c);
    cr_assert_eq(list_erase(lst, nc), list_end(lst));
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);

    /* Single-element detach -> empty */
    struct ListNode *nd = list_push_front(lst, &d);
    cr_assert_eq(list_detach(lst, nd), list_end(lst));
    cr_assert(list_empty(lst));
    cr_assert_eq(list_size(lst), 0);
}

struct SortItem {
    int key;
    int seq;
};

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

static int cmp_sort_item(const void *a, const void *b) {
    const struct SortItem *ia = (const struct SortItem *)a;
    const struct SortItem *ib = (const struct SortItem *)b;
    return (ia->key > ib->key) - (ia->key < ib->key);
}

Test(linked_list, sort_boundary) {
    /* Empty list */
    list_sort(lst, cmp_int);
    cr_assert(list_empty(lst));
    cr_assert_eq(list_begin(lst), list_end(lst));

    /* Single-element list */
    int v = 42;
    struct ListNode *node = list_push_back(lst, &v);
    list_sort(lst, cmp_int);
    cr_assert_eq(list_size(lst), 1);
    cr_assert_eq(list_begin(lst), node);
    cr_assert_eq(list_node_next(node), list_end(lst));
    cr_assert_eq(list_node_prev(node), list_end(lst));
    cr_assert_eq(*(int *)list_front(lst), 42);
}

Test(linked_list, sort_basic) {
    int input[]    = {5, 2, 8, 2, 1, 9, 4, 7, 3};
    int expected[] = {1, 2, 2, 3, 4, 5, 7, 8, 9};
    size_t n = sizeof(input) / sizeof(input[0]);
    for (size_t i = 0; i < n; ++i) {
        list_push_back(lst, &input[i]);
    }

    list_sort(lst, cmp_int);
    list_sort(lst, cmp_int);  /* Idempotent on already-sorted list */
    cr_assert_eq(list_size(lst), n);

    /* Verify both next and prev links */
    struct ListNode *fwd = list_begin(lst);
    struct ListNode *bwd = list_node_prev(list_end(lst));
    for (size_t i = 0; i < n; ++i) {
        cr_assert_eq(*(int *)list_node_data(fwd), expected[i]);
        cr_assert_eq(*(int *)list_node_data(bwd), expected[n - 1 - i]);
        fwd = list_node_next(fwd);
        bwd = list_node_prev(bwd);
    }
    cr_assert_eq(fwd, list_end(lst));
    cr_assert_eq(bwd, list_end(lst));

    /* Mutable after sort */
    int front_v = 0, back_v = 10;
    list_push_front(lst, &front_v);
    list_push_back(lst, &back_v);
    cr_assert_eq(*(int *)list_front(lst), 0);
    cr_assert_eq(*(int *)list_back(lst), 10);
}

Test(linked_list, sort_stability) {
    struct List *items = new_list(sizeof(struct SortItem), NULL);
    cr_assert_not_null(items);

    struct SortItem input[] = {
        {2, 0}, {1, 1}, {2, 2}, {3, 3},
        {1, 4}, {2, 5}, {0, 6}, {1, 7}
    };
    struct SortItem expected[] = {
        {0, 6},
        {1, 1}, {1, 4}, {1, 7},
        {2, 0}, {2, 2}, {2, 5},
        {3, 3}
    };
    size_t n = sizeof(input) / sizeof(input[0]);
    for (size_t i = 0; i < n; ++i) {
        list_push_back(items, &input[i]);
    }

    list_sort(items, cmp_sort_item);

    struct ListNode *cur = list_begin(items);
    for (size_t i = 0; i < n; ++i) {
        const struct SortItem *got = (const struct SortItem *)list_node_data(cur);
        cr_assert_eq(got->key, expected[i].key);
        cr_assert_eq(got->seq, expected[i].seq);
        cur = list_node_next(cur);
    }
    cr_assert_eq(cur, list_end(items));

    free_list(items);
}

Test(linked_list_ptr, sort) {
    int *a = int_ptr(30), *b = int_ptr(10), *c = int_ptr(40), *d = int_ptr(20);
    list_push_back(lst, &a);
    struct ListNode *node_10 = list_push_back(lst, &b);
    list_push_back(lst, &c);
    list_push_back(lst, &d);

    list_sort(lst, cmp_int_ptr);

    /* Node pointer remains valid after relinking */
    cr_assert_eq(list_begin(lst), node_10);

    int expected[] = {10, 20, 30, 40};
    struct ListNode *cur = list_begin(lst);
    for (size_t i = 0; i < 4; ++i) {
        cr_assert_eq(**(int **)list_node_data(cur), expected[i]);
        cur = list_node_next(cur);
    }
    cr_assert_eq(cur, list_end(lst));
}