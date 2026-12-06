#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef uint64_t (*MapHashFn)(const void *key);
typedef bool (*MapEqualFn)(const void *key1, const void *key2);
typedef void (*MapFreeFn)(void *data);

struct Map;
struct MapEntry;

const void *map_entry_key(const struct Map *mp, const struct MapEntry *entry);
      void *map_entry_val(const struct Map *mp, const struct MapEntry *entry);

struct Map *new_map(size_t key_size, size_t val_size, MapHashFn hash_fn, MapEqualFn equal_fn, MapFreeFn key_free_fn, MapFreeFn val_free_fn);
bool map_empty(const struct Map *mp);
size_t map_size(const struct Map *mp);
size_t map_capacity(const struct Map *mp);
bool map_rehash(struct Map *mp, size_t size);
bool map_reserve(struct Map *mp, size_t size);

struct MapEntry *map_begin(const struct Map *mp);
struct MapEntry *map_end(const struct Map *mp);
struct MapEntry *map_entry_next(const struct Map *mp, const struct MapEntry *entry);

struct MapEntry *map_find(const struct Map *mp, const void *key);  // return map end when key not found
bool map_contains(const struct Map *mp, const void *key);

struct MapEntry *map_insert(struct Map *mp, const void *key, const void *val);  // return entry or NULL if failed, doesn't update if key exists
struct MapEntry *map_assign(struct Map *mp, const void *key, const void *val);  // return entry or NULL if failed
bool map_erase(struct Map *mp, const void *key);  // return true if erased, false if key not found
struct MapEntry *map_erase_entry(struct Map *mp, struct MapEntry *entry);  // return next entry or map end

void map_clear(struct Map *mp);
void free_map(struct Map *mp);
