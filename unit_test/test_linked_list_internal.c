#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>

#include "../src/data_struct/linked_list.c"

static int free_calls;

static void count_free(void *ptr) {
    (void)ptr;
    ++free_calls;
}

Test(linked_list_internal, free_list_node_accepts_null) {
    free_calls = 0;
    free_list_node(NULL, count_free);
    cr_assert_eq(free_calls, 0);
}

Test(linked_list_internal, free_list_node_calls_callback_for_node) {
    int value = 1;
    struct ListNode *node = malloc(sizeof(*node));
    cr_assert_not_null(node);
    memcpy(node->data, &value, sizeof(value));
    free_calls = 0;
    free_list_node(node, count_free);
    cr_assert_eq(free_calls, 1);
}
