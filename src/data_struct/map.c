#include "map.h"
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define ALIGN_UP(n, align) (((n) + (align) - 1) & ~((align) - 1))
#define FIB_HASH_64 UINT64_C(0x9E3779B97F4A7C15)

struct Map {
    uint8_t _shift;  // capacity = 2^(64 - _shift)
    struct List *_lst;
    struct ListNode **_buckets;
    size_t _key_size, _val_size, _val_offset;
    MapHashFn _hash_fn;
    MapEqualFn _equal_fn;
    MapFreeFn _key_free_fn, _val_free_fn;
};

enum ResizeState {
    RESIZE_NO_CHANGE,
    RESIZE_REALLOCATED,
    RESIZE_OOM
};

static void *map_list_node_key(const struct Map *mp, const struct ListNode *node) {
    (void)mp;
    return list_node_data(node);
}

static void *map_list_node_val(const struct Map *mp, const struct ListNode *node) {
    return (uint8_t *)list_node_data(node) + mp->_val_offset;
}

const void *map_entry_key(const struct Map *mp, const struct MapEntry *entry) {
    assert(mp != NULL);
    assert(entry != NULL);
    return map_list_node_key(mp, (const struct ListNode *)entry);
}

void *map_entry_val(const struct Map *mp, const struct MapEntry *entry) {
    assert(mp != NULL);
    assert(entry != NULL);
    return map_list_node_val(mp, (const struct ListNode *)entry);
}

struct Map *new_map(size_t key_size, size_t val_size, MapHashFn hash_fn, MapEqualFn equal_fn, MapFreeFn key_free_fn, MapFreeFn val_free_fn) {
    assert(hash_fn != NULL);
    assert(equal_fn != NULL);
    struct Map *mp = malloc(sizeof(struct Map));
    if (mp == NULL) return NULL;
    size_t alignment = _Alignof(max_align_t);
    size_t val_offset = ALIGN_UP(key_size, alignment);
    size_t entry_size = val_offset + val_size;
    struct List *lst = new_list(entry_size, NULL);  // list free fn = NULL: call key/val free fn myself
    if (lst == NULL) {
        free(mp);
        return NULL;
    }
    *mp = (struct Map){
        ._shift = 64, 
        ._lst = lst, 
        ._buckets = NULL, 
        ._key_size = key_size, 
        ._val_size = val_size, 
        ._val_offset = val_offset, 
        ._hash_fn = hash_fn, 
        ._equal_fn = equal_fn, 
        ._key_free_fn = key_free_fn, 
        ._val_free_fn = val_free_fn
    };
    return mp;
}

bool map_empty(const struct Map *mp) {
    assert(mp != NULL);
    return list_empty(mp->_lst);
}

size_t map_size(const struct Map *mp) {
    assert(mp != NULL);
    assert(mp->_lst != NULL);
    return list_size(mp->_lst);
}

size_t map_capacity(const struct Map *mp) {
    assert(mp != NULL);
    // avoiding 1 << 64 UB
    return mp->_shift == 64 ? 0 : ((size_t)1 << (64 - mp->_shift));
}

static size_t map_bucket_idx(const struct Map *mp, uint64_t hash) {
    uint64_t idx = hash ^ (uint64_t)(uintptr_t)mp;
    idx ^= idx >> 32;
    idx *= FIB_HASH_64;
    idx >>= mp->_shift;
    return (size_t)idx;
}

static size_t map_key_bucket_idx(const struct Map *mp, const void *key) {
    return map_bucket_idx(mp, mp->_hash_fn(key));
}

static bool map_find_slot(const struct Map *mp, const void *key, size_t *out_idx, struct ListNode **out_node) {
    if (mp->_buckets == NULL) return false;
    size_t idx = map_key_bucket_idx(mp, key);
    if (out_idx != NULL) *out_idx = idx;
    const struct ListNode *end = list_end(mp->_lst);
    const struct ListNode *node = map_empty(mp) ? NULL : mp->_buckets[idx];
    if (node == NULL) {  // bucket is empty
        if (out_node != NULL) *out_node = (struct ListNode *)end;
        return false;
    }
    while (node != end) {
        if (map_key_bucket_idx(mp, map_list_node_key(mp, node)) != idx) break;
        if (mp->_equal_fn(map_list_node_key(mp, node), key)) {
            if (out_node != NULL) *out_node = (struct ListNode *)node;
            return true;
        }
        node = list_node_next(node);
    }
    if (out_node != NULL) *out_node = (struct ListNode *)node;
    return false;
}

static size_t min_cap(size_t size) {  // min 2^k >= size * 4/3
    size_t pw2 = (size_t)2 << (63 - __builtin_clzll(size | 1));  // min bucket num = 2
    return pw2 << (size > (pw2 - (pw2 >> 2)));
}

static enum ResizeState map_resize_internal(struct Map *mp, size_t size) {
    assert(mp != NULL);

    struct List *old_lst = mp->_lst;
    struct ListNode **old_buckets = mp->_buckets;
    size_t old_shift = mp->_shift;

    if (size < map_size(mp)) size = map_size(mp);
    size_t cap = min_cap(size);
    uint8_t new_shift = 64 - __builtin_ctzll(cap);
    if (new_shift == old_shift) return RESIZE_NO_CHANGE;
    size_t entry_size = mp->_val_offset + mp->_val_size;

    mp->_shift = new_shift;
    mp->_lst = new_list(entry_size, NULL);
    mp->_buckets = calloc(cap, sizeof(struct ListNode *));
    if (mp->_lst == NULL || mp->_buckets == NULL) goto cleanup;

    while (!list_empty(old_lst)) {
        struct ListNode *node = list_begin(old_lst);
        size_t idx = 0;
        struct ListNode *next_node = NULL;
        assert(!map_contains(mp, map_list_node_key(mp, node)));
        map_find_slot(mp, map_list_node_key(mp, node), &idx, &next_node);
        list_splice(mp->_lst, next_node, old_lst, node);
        if (mp->_buckets[idx] == NULL) mp->_buckets[idx] = node;
    }
    free_list(old_lst);
    free(old_buckets);
    return RESIZE_REALLOCATED;

cleanup:
    free_list(mp->_lst);
    free(mp->_buckets);
    mp->_shift = old_shift;
    mp->_lst = old_lst;
    mp->_buckets = old_buckets;
    return RESIZE_OOM;
}

bool map_rehash(struct Map *mp, size_t size) {
    return map_resize_internal(mp, size) != RESIZE_OOM;
}

bool map_reserve(struct Map *mp, size_t size) {
    assert(mp != NULL);
    return size <= map_size(mp) || map_rehash(mp, size);
}

struct MapEntry *map_begin(const struct Map *mp) {
    assert(mp != NULL);
    return (struct MapEntry *)list_begin(mp->_lst);
}

struct MapEntry *map_end(const struct Map *mp) {
    assert(mp != NULL);
    return (struct MapEntry *)list_end(mp->_lst);
}

struct MapEntry *map_entry_next(const struct Map *mp, const struct MapEntry *entry) {
    assert(mp != NULL);
    assert(entry != NULL);
    (void)mp;
    return (struct MapEntry *)list_node_next((const struct ListNode *)entry);
}

struct MapEntry *map_find(const struct Map *mp, const void *key) {
    assert(mp != NULL);
    struct ListNode *node = NULL;
    if (map_find_slot(mp, key, NULL, &node)) return (struct MapEntry *)node;
    return map_end(mp);
}

bool map_contains(const struct Map *mp, const void *key) {
    assert(mp != NULL);
    return map_find_slot(mp, key, NULL, NULL);
}

static void map_free_list_node_key(struct Map *mp, struct ListNode *node) {
    if (mp->_key_free_fn != NULL) {
        void *key = map_list_node_key(mp, node);
        if (key != NULL) {
            mp->_key_free_fn(key);
        }
    }
}

static void map_free_list_node_val(struct Map *mp, struct ListNode *node) {
    if (mp->_val_free_fn != NULL) {
        void *val = map_list_node_val(mp, node);
        if (val != NULL) {
            mp->_val_free_fn(val);
        }
    }
}

static void map_list_node_set_key(struct Map *mp, struct ListNode *node, const void *key) {
    if (mp->_key_size == 0) return;
    assert(key != NULL);
    memcpy(map_list_node_key(mp, node), key, mp->_key_size);
}

static void map_list_node_set_val(struct Map *mp, struct ListNode *node, const void *val) {
    if (mp->_val_size == 0) return;
    assert(val != NULL);
    memcpy(map_list_node_val(mp, node), val, mp->_val_size);
}

static struct ListNode *map_insert_node(struct Map *mp, size_t idx, struct ListNode *next_node, const void *key, const void *val) {
    enum ResizeState state = map_resize_internal(mp, map_size(mp) + 1);
    if (state == RESIZE_OOM) return NULL;
    if (state == RESIZE_REALLOCATED) {
        map_find_slot(mp, key, &idx, &next_node);
    }
    struct ListNode *node = list_emplace(mp->_lst, next_node);
    if (node == NULL) return NULL;
    if (mp->_buckets[idx] == NULL) mp->_buckets[idx] = node;
    map_list_node_set_key(mp, node, key);
    map_list_node_set_val(mp, node, val);
    return node;
}

struct MapEntry *map_insert(struct Map *mp, const void *key, const void *val) {
    assert(mp != NULL);
    size_t idx = 0;
    struct ListNode *node = NULL;
    if (map_find_slot(mp, key, &idx, &node)) {
        return (struct MapEntry *)node;
    }
    return (struct MapEntry *)map_insert_node(mp, idx, node, key, val);
}

struct MapEntry *map_assign(struct Map *mp, const void *key, const void *val) {
    assert(mp != NULL);
    size_t idx = 0;
    struct ListNode *node = NULL;
    if (map_find_slot(mp, key, &idx, &node)) {
        map_free_list_node_val(mp, node);
        map_list_node_set_val(mp, node, val);
        return (struct MapEntry *)node;
    }
    return (struct MapEntry *)map_insert_node(mp, idx, node, key, val);
}

static void map_free_entry(struct Map *mp, struct ListNode *node) {
    map_free_list_node_key(mp, node);
    map_free_list_node_val(mp, node);
}

static struct ListNode *map_erase_list_node(struct Map *mp, struct ListNode *node) {
    size_t idx = map_key_bucket_idx(mp, map_list_node_key(mp, node));
    if (mp->_buckets[idx] == node) {
        struct ListNode *next = list_node_next(node);
        if (next != list_end(mp->_lst) && map_key_bucket_idx(mp, map_list_node_key(mp, next)) == idx) {
            mp->_buckets[idx] = next;
        } else {
            mp->_buckets[idx] = NULL;
        }
    }
    map_free_entry(mp, node);
    return list_erase(mp->_lst, node);
}

bool map_erase(struct Map *mp, const void *key) {
    assert(mp != NULL);
    struct ListNode *node = NULL;
    if (map_find_slot(mp, key, NULL, &node)) {
        map_erase_list_node(mp, node);
        return true;
    }
    return false;
}

struct MapEntry *map_erase_entry(struct Map *mp, struct MapEntry *entry) {
    assert(mp != NULL);
    assert(entry != NULL);
    assert(entry != map_end(mp));
    assert(({
        struct ListNode *node = NULL;
        map_find_slot(mp, map_entry_key(mp, entry), NULL, &node);
        (struct MapEntry *)node == entry;
    }));
    return (struct MapEntry *)map_erase_list_node(mp, (struct ListNode *)entry);
}

static void map_free_all_entries(struct Map *mp) {
    if (mp->_key_free_fn != NULL || mp->_val_free_fn != NULL) {
        struct ListNode *end = list_end(mp->_lst);
        for (struct ListNode *node = list_begin(mp->_lst); node != end; node = list_node_next(node)) {
            map_free_entry(mp, node);
        }
    }
}

static void map_free_list(struct Map *mp) {
    map_free_all_entries(mp);
    free_list(mp->_lst);
}

static void map_free_buckets(struct Map *mp) {
    free(mp->_buckets);
}

void map_clear(struct Map *mp) {
    assert(mp != NULL);
    if (map_empty(mp)) return;
    map_free_all_entries(mp);
    list_clear(mp->_lst);
    if (mp->_buckets != NULL) {
        memset(mp->_buckets, 0, sizeof(struct ListNode *) * map_capacity(mp));
    }
}

void free_map(struct Map *mp) {
    if (mp == NULL) return;
    map_free_list(mp);
    map_free_buckets(mp);
    free(mp);
}
