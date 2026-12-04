#pragma once
#include <stddef.h>
#include <stdbool.h>

typedef void (*ListFreeFn)(void *data);
typedef int  (*ListCmpFn)(const void *a, const void *b);

struct ListNode;
struct List;

struct ListNode *list_node_next(const struct ListNode *node);
struct ListNode *list_node_prev(const struct ListNode *node);
void *list_node_data(const struct ListNode *node);

struct List *new_list(size_t elem_size, ListFreeFn free_fn);
bool list_empty(const struct List *lst);
size_t list_size(const struct List *lst);

struct ListNode *list_begin(const struct List *lst);
struct ListNode *list_end(const struct List *lst);
void *list_front(const struct List *lst);
void *list_back(const struct List *lst);

struct ListNode *list_insert(struct List *lst, struct ListNode *next_node, const void *data);  // return new node or NULL if failed
struct ListNode *list_emplace(struct List *lst, struct ListNode *next_node);  // return new node or NULL if failed
struct ListNode *list_erase(struct List *lst, struct ListNode *node);  // return next node or list end
struct ListNode *list_detach(struct List *lst, struct ListNode *node);  // return next node or list end, never frees data

struct ListNode *list_push_front(struct List *lst, const void *data);  // return new node or NULL if failed
struct ListNode *list_push_back(struct List *lst, const void *data);  // return new node or NULL if failed
struct ListNode *list_emplace_front(struct List *lst);  // return new node or NULL if failed
struct ListNode *list_emplace_back(struct List *lst);  // return new node or NULL if failed
struct ListNode *list_pop_front(struct List *lst);  // return next node or list end
struct ListNode *list_pop_back(struct List *lst);  // return next node or list end

void list_splice(struct List *dst, struct ListNode *next_node, struct List *src, struct ListNode *node);
void list_sort(struct List *lst, ListCmpFn cmp);

void list_clear(struct List *lst);
void free_list(struct List *lst);
