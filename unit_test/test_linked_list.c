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

    cr_assert_eq(list_pop_back(lst), list_end(lst));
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

    cr_assert_eq(list_pop_back(lst), list_end(lst));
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

// TODO: test list_splice