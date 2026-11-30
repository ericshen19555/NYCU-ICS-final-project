#include "linked_list.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

struct ListNode {
    struct ListNode *prev, *next;
    _Alignas(max_align_t) uint8_t data[];
};
struct List {
    struct ListNode _sentinel;
    size_t _size;
    size_t _elem_size;
    ListFreeFn _free_fn;
};

static struct ListNode *new_list_node(size_t _elem_size) {
    struct ListNode *node = malloc(sizeof(struct ListNode) + _elem_size);
    if (node == NULL) return NULL;
    node->prev = node->next = NULL;
    return node;
}

struct ListNode *list_node_next(const struct ListNode *node) {
    assert(node != NULL);
    return node->next;
}

struct ListNode *list_node_prev(const struct ListNode *node) {
    assert(node != NULL);
    return node->prev;
}

void *list_node_data(const struct ListNode *node) {
    assert(node != NULL);
    return (void *)node->data;
}

static void free_list_node(struct ListNode *node, ListFreeFn free_fn) {
    if (node == NULL) return;
    if (free_fn != NULL) free_fn(node->data);
    free(node);
}

struct List *new_list(size_t elem_size, ListFreeFn free_fn) {
    struct List *lst = malloc(sizeof(struct List));
    if (lst == NULL) return NULL;
    lst->_sentinel = (struct ListNode){
        .prev = &lst->_sentinel, 
        .next = &lst->_sentinel
    };
    lst->_size = 0;
    lst->_elem_size = elem_size;
    lst->_free_fn = free_fn;
    return lst;
}

bool list_empty(const struct List *lst) {
    assert(lst != NULL);
    return list_begin(lst) == list_end(lst);
}

size_t list_size(const struct List *lst) {
    assert(lst != NULL);
    return lst->_size;
}

struct ListNode *list_begin(const struct List *lst) {
    assert(lst != NULL);
    return lst->_sentinel.next;
}

struct ListNode *list_end(const struct List *lst) {
    assert(lst != NULL);
    return (struct ListNode *)&lst->_sentinel;
}

void *list_front(const struct List *lst) {
    assert(!list_empty(lst));
    return list_node_data(list_begin(lst));
}

void *list_back(const struct List *lst) {
    assert(!list_empty(lst));
    return list_node_data(list_node_prev(list_end(lst)));
}

static void list_link(struct ListNode *node, struct ListNode *next_node) {
    node->next = next_node;
    node->prev = list_node_prev(next_node);
    list_node_prev(next_node)->next = node;
    next_node->prev = node;
}

static struct ListNode *list_unlink(struct ListNode *node) {
    list_node_prev(node)->next = list_node_next(node);
    list_node_next(node)->prev = list_node_prev(node);
    return list_node_next(node);
}

struct ListNode *list_insert(struct List *lst, struct ListNode *next_node, const void *data) {
    assert(lst != NULL);
    assert(next_node != NULL);
    assert(data != NULL);
    struct ListNode *new_node = new_list_node(lst->_elem_size);
    if (new_node == NULL) return NULL;
    ++lst->_size;
    memcpy(list_node_data(new_node), data, lst->_elem_size);
    list_link(new_node, next_node);
    return new_node;
}

struct ListNode *list_emplace(struct List *lst, struct ListNode *next_node) {
    assert(lst != NULL);
    assert(next_node != NULL);
    struct ListNode *new_node = new_list_node(lst->_elem_size);
    if (new_node == NULL) return NULL;
    ++lst->_size;
    list_link(new_node, next_node);
    return new_node;
}

struct ListNode *list_erase(struct List *lst, struct ListNode *node) {
    assert(lst != NULL);
    assert(node != NULL);
    assert(node != list_end(lst));
    struct ListNode *ret = list_unlink(node);
    --lst->_size;
    free_list_node(node, lst->_free_fn);
    return ret;
}

struct ListNode *list_detach(struct List *lst, struct ListNode *node) {
    assert(lst != NULL);
    assert(node != NULL);
    assert(node != list_end(lst));
    struct ListNode *ret = list_unlink(node);
    --lst->_size;
    free_list_node(node, NULL);
    return ret;
}

void list_splice(struct List *dst, struct ListNode *next_node, struct List *src, struct ListNode *node) {
    assert(dst != NULL);
    assert(next_node != NULL);
    assert(src != NULL);
    assert(node != NULL);
    assert(node != list_end(src));
    assert(src->_elem_size == dst->_elem_size);
    if (next_node == node || next_node == list_node_next(node)) return;  // rudust
    if (dst != src) {
        ++dst->_size;
        --src->_size;
    }
    list_unlink(node);
    list_link(node, next_node);
}

struct ListNode *list_push_front(struct List *lst, const void *data) {
    return list_insert(lst, list_begin(lst), data);
}

struct ListNode *list_push_back(struct List *lst, const void *data) {
    return list_insert(lst, list_end(lst), data);
}

struct ListNode *list_emplace_front(struct List *lst) {
    return list_emplace(lst, list_begin(lst));
}

struct ListNode *list_emplace_back(struct List *lst) {
    return list_emplace(lst, list_end(lst));
}

struct ListNode *list_pop_front(struct List *lst) {
    return list_erase(lst, list_begin(lst));
}

struct ListNode *list_pop_back(struct List *lst) {
    return list_erase(lst, list_node_prev(list_end(lst)));
}

void list_clear(struct List *lst) {
    assert(lst != NULL);
    while (!list_empty(lst)) list_pop_back(lst);
}

void free_list(struct List *lst) {
    if (lst == NULL) return;
    list_clear(lst);
    free(lst);
}
