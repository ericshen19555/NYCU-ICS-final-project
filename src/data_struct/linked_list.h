#pragma once
#include <stdlib.h>
#include <stdbool.h>

struct ListNode;
struct List;

struct List *init_list(void);
struct ListNode *list_begin(const struct List *lst);
struct ListNode *list_end(const struct List *lst);
struct ListNode *node_next(const struct ListNode *node);
struct ListNode *node_prev(const struct ListNode *node);
void *node_data(const struct ListNode *node);
void *list_front(const struct List *lst);
void *list_back(const struct List *lst);
bool list_empty(const struct List *lst);
struct ListNode *list_insert(struct ListNode *next_node, void *data);
struct ListNode *list_erase(struct ListNode *erase_node);
void list_push_front(struct List *lst, void *data);
void list_push_back(struct List *lst, void *data);
void list_pop_front(struct List *lst);
void list_pop_back(struct List *lst);
void free_list(struct List *lst);
