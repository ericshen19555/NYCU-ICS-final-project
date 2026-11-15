// gcc -std=c11 -Wall -Wextra -Isrc unit_test/test_linked_list.c src/data_struct/linked_list.c -o run_tests -lcriterion && ./run_tests --verbose && rm -f run_tests

#include <criterion/criterion.h>

#include "data_struct/linked_list.h"

static struct List *lst = NULL;

void setup(void) {
    lst = init_list();
    cr_assert_not_null(lst);
}

void teardown(void) {
    free_list(lst);
}

TestSuite(linked_list, .init = setup, .fini = teardown);

Test(linked_list, init_empty) {
    cr_assert(list_empty(lst));
    cr_assert_eq(list_begin(lst), list_end(lst));
}

Test(linked_list, push_front_back) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &b);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(*(int *)list_front(lst), b);
    cr_assert_eq(*(int *)list_back(lst), b);
    list_push_back(lst, &c);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(*(int *)list_front(lst), b);
    cr_assert_eq(*(int *)list_back(lst), c);
    list_push_front(lst, &a);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(*(int *)list_front(lst), a);
    cr_assert_eq(*(int *)list_back(lst), c);
}

Test(linked_list, pop_front_back) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &b);
    list_push_back(lst, &c);

    list_pop_back(lst);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(*(int *)list_front(lst), a);
    cr_assert_eq(*(int *)list_back(lst), b);
    list_pop_front(lst);
    cr_assert_not(list_empty(lst));
    cr_assert_eq(*(int *)list_front(lst), b);
    cr_assert_eq(*(int *)list_back(lst), b);
    list_pop_back(lst);
    cr_assert(list_empty(lst));
}

Test(linked_list, insert) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &c);

    struct ListNode *node = list_insert(node_prev(list_end(lst)), &b);
    cr_assert_eq(*(int *)node_data(node), b);
    cr_assert_eq(node_prev(node), list_begin(lst));
    cr_assert_eq(*(int *)node_data(node_prev(node)), a);
    cr_assert_eq(node_next(node), node_prev(list_end(lst)));
    cr_assert_eq(*(int *)node_data(node_next(node)), c);
}

Test(linked_list, erase) {
    int a = 10, b = 20, c = 30;
    list_push_back(lst, &a);
    list_push_back(lst, &b);
    list_push_back(lst, &c);

    struct ListNode *node = node_next(list_begin(lst));
    cr_assert_eq(*(int *)node_data(node), b);
    struct ListNode *next_node = list_erase(node);
    cr_assert_eq(*(int *)node_data(next_node), c);
    cr_assert_eq(node_prev(next_node), list_begin(lst));
    cr_assert_eq(*(int *)node_data(node_prev(next_node)), a);
}