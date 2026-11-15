#include "linked_list.h"

struct ListNode {
    void *data;
    struct ListNode *prev, *next;
};
struct List {
    struct ListNode _sentinel;
};

static struct ListNode *new_list_node(void *data) {
    struct ListNode *node = malloc(sizeof(struct ListNode));
    if (node == NULL) return NULL;
    *node = (struct ListNode){
        .data = data, 
        .prev = NULL, 
        .next = NULL
    };
    return node;
}

static void free_list_node(struct ListNode *node) {
    if (node == NULL) return;
    free(node);
}

struct List *init_list(void) {
    struct List *lst = malloc(sizeof(struct List));
    if (lst == NULL) return NULL;
    lst->_sentinel = (struct ListNode){
        .data = NULL, 
        .prev = &lst->_sentinel, 
        .next = &lst->_sentinel
    };
    return lst;
}

struct ListNode *list_begin(const struct List *lst) {
    return lst->_sentinel.next;
}

struct ListNode *list_end(const struct List *lst) {
    return (struct ListNode *)&lst->_sentinel;
}

struct ListNode *node_next(const struct ListNode *node) {
    return node->next;
}

struct ListNode *node_prev(const struct ListNode *node) {
    return node->prev;
}

void *node_data(const struct ListNode *node) {
    return node->data;
}

void *list_front(const struct List *lst) {
    return list_begin(lst)->data;
}

void *list_back(const struct List *lst) {
    return node_prev(list_end(lst))->data;
}

bool list_empty(const struct List *lst) {
    return list_begin(lst) == list_end(lst);
}

struct ListNode *list_insert(struct ListNode *next_node, void *data) {
    struct ListNode *new_node = new_list_node(data);
    new_node->next = next_node;
    new_node->prev = node_prev(next_node);
    node_prev(next_node)->next = new_node;
    next_node->prev = new_node;
    return new_node;
}

void list_push_front(struct List *lst, void *data) {
    list_insert(list_begin(lst), data);
}

void list_push_back(struct List *lst, void *data) {
    list_insert(list_end(lst), data);
}

struct ListNode *list_erase(struct ListNode *node) {
    node_prev(node)->next = node_next(node);
    node_next(node)->prev = node_prev(node);
    struct ListNode *ret = node_next(node);
    free_list_node(node);
    return ret;
}

void list_pop_front(struct List *lst) {
    list_erase(list_begin(lst));
}

void list_pop_back(struct List *lst) {
    list_erase(node_prev(list_end(lst)));
}

void free_list(struct List *lst) {
    if (lst == NULL) return;
    while (!list_empty(lst)) list_pop_back(lst);
    free(lst->_sentinel.data);  // though it should be NULL
    free(lst);
}
