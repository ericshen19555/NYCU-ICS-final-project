#include "vector.h"
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include <sys/types.h>

struct Vector {
    size_t _size;
    size_t _capacity;
    size_t _elem_size;
    VectorFreeFn _free_fn;
    uint8_t *_data;
};

static size_t vector_ptr_offset(const struct Vector *vec, const void *pos) {
    assert(vec != NULL);
    if (vec->_data == NULL) {
        assert(pos == NULL);
        return 0;
    }
    return (const uint8_t *)pos - vec->_data;
}

static uint8_t *vector_ptr_at_offset(const struct Vector *vec, size_t offset) {
    assert(vec != NULL);
    assert(vec->_data != NULL);
    return vec->_data + offset;
}

static uint8_t *vector_ptr(const struct Vector *vec, size_t idx) {
    assert(vec != NULL);
    if (vec->_data == NULL) {
        assert(idx == 0);
        return NULL;
    }
    return vector_ptr_at_offset(vec, idx * vec->_elem_size);
}

static void vector_free_interval(struct Vector *vec, uint8_t *first, uint8_t *last) {
    assert(vec != NULL);
    assert(vector_ptr(vec, 0) <= first && first <= last);
    assert(((uint8_t *)first - vec->_data) % vec->_elem_size == 0);
    assert(((uint8_t *)last - vec->_data) % vec->_elem_size == 0);
    if (vec->_free_fn == NULL) return;
    for (uint8_t *it = first; it != last; it += vec->_elem_size) {
        vec->_free_fn(it);
    }
}

struct Vector *new_vector(size_t elem_size, VectorFreeFn free_fn) {
    assert(elem_size != 0);
    struct Vector *vec = malloc(sizeof(struct Vector));
    if (vec == NULL) return NULL;
    *vec = (struct Vector){
        ._size = 0,
        ._capacity = 0,
        ._elem_size = elem_size,
        ._free_fn = free_fn,
        ._data = NULL
    };
    return vec;
}

bool vector_empty(const struct Vector *vec) {
    return vector_size(vec) == 0;
}

size_t vector_size(const struct Vector *vec) {
    assert(vec != NULL);
    return vec->_size;
}

size_t vector_capacity(const struct Vector *vec) {
    assert(vec != NULL);
    return vec->_capacity;
}

static bool vector_realloc(struct Vector *vec, size_t cap) {
    assert(vec != NULL);
    if (cap == 0) {  // avoid realloc(0) UB
        free(vec->_data);
        vec->_data = NULL;
        vec->_capacity = 0;
        return true;
    }
    uint8_t *new_data = realloc(vec->_data, cap * vec->_elem_size);
    if (new_data == NULL) return false;
    vec->_data = new_data;
    vec->_capacity = cap;
    return true;
}

static bool vector_grow(struct Vector *vec, size_t min_cap) {
    assert(vec != NULL);
    if (min_cap <= vec->_capacity) return true;
    size_t new_cap = vec->_capacity ? (vec->_capacity << 1) : 4;
    if (new_cap < min_cap) new_cap = min_cap;
    return vector_realloc(vec, new_cap);
}

bool vector_resize(struct Vector *vec, size_t size) {
    assert(vec != NULL);
    size_t old_size = vec->_size;
    if (size == old_size) return true;
    if (size < old_size) {
        vec->_size = size;
        vector_free_interval(vec, vector_ptr(vec, size), vector_ptr(vec, old_size));
    } else {
        if (!vector_grow(vec, size)) return false;
        memset(vector_ptr(vec, old_size), 0, (size - old_size) * vec->_elem_size);
        vec->_size = size;
    }
    return true;
}

bool vector_reserve(struct Vector *vec, size_t capacity) {
    assert(vec != NULL);
    if (capacity <= vec->_capacity) return true;
    return vector_grow(vec, capacity);
}

bool vector_shrink_to_fit(struct Vector *vec) {
    assert(vec != NULL);
    return vector_realloc(vec, vec->_size);
}

bool vector_assign(struct Vector *vec, size_t n, const void *value) {
    if (n <= vec->_capacity) {
        vector_clear(vec);
    } else {
        uint8_t *new_data = malloc(n * vec->_elem_size);
        if (new_data == NULL) return false;
        vector_clear(vec);
        free(vec->_data);
        vec->_data = new_data;
        vec->_capacity = n;
    }
    size_t elem_size = vec->_elem_size;
    for (uint8_t *ptr = vector_ptr(vec, 0); ptr != vector_ptr(vec, n); ptr += elem_size) {
        memcpy(ptr, value, elem_size);
    }
    vec->_size = n;
    return true;
}

void *vector_data(const struct Vector *vec) {
    assert(vec != NULL);
    return (void *)vec->_data;
}

void *vector_begin(const struct Vector *vec) {
    assert(vec != NULL);
    return (void *)vector_ptr(vec, 0);
}

void *vector_end(const struct Vector *vec) {
    assert(vec != NULL);
    return (void *)vector_ptr(vec, vec->_size);
}

void *vector_front(const struct Vector *vec) {
    assert(vec != NULL);
    assert(!vector_empty(vec));
    return (void *)vector_ptr(vec, 0);
}

void *vector_back(const struct Vector *vec) {
    assert(vec != NULL);
    assert(!vector_empty(vec));
    return (void *)vector_ptr(vec, vec->_size - 1);
}

void *vector_get(const struct Vector *vec, size_t index) {
    assert(vec != NULL);
    assert(index < vec->_size);
    return (void *)vector_ptr(vec, index);
}

void *vector_at(const struct Vector *vec, size_t index) {
    assert(vec != NULL);
    if (index >= vec->_size) return NULL;
    return vector_get(vec, index);
}

void vector_set(const struct Vector *vec, size_t index, const void *value) {
    assert(vec != NULL);
    assert(index < vec->_size);
    vector_iter_set(vec, vector_ptr(vec, index), value);
}

void vector_iter_set(const struct Vector *vec, void *pos, const void *value) {
    assert(vec != NULL);
    assert(vector_ptr(vec, 0) <= (uint8_t *)pos && (uint8_t *)pos < vector_ptr(vec, vec->_size));
    assert(((uint8_t *)pos - vec->_data) % vec->_elem_size == 0);
    if (vec->_free_fn != NULL) vec->_free_fn(pos);
    memcpy(pos, value, vec->_elem_size);
}

void *vector_insert(struct Vector *vec, void *pos, const void *value) {
    pos = vector_emplace(vec, pos);
    if (pos == NULL) return NULL;
    vector_iter_set(vec, pos, value);
    return pos;
}

void *vector_emplace(struct Vector *vec, void *pos) {
    assert(vec != NULL);
    assert(vector_ptr(vec, 0) <= (uint8_t *)pos && (uint8_t *)pos <= vector_ptr(vec, vec->_size));
    if (vec->_size == vec->_capacity) {
        size_t offset = vector_ptr_offset(vec, pos);  // avoiding pointer invalidation
        if (!vector_grow(vec, vec->_size + 1)) return NULL;
        pos = vector_ptr_at_offset(vec, offset);
    }
    size_t elem_size = vec->_elem_size;
    memmove((uint8_t *)pos + elem_size, pos, vector_ptr(vec, vec->_size) - (uint8_t *)pos);
    memset(pos, 0, elem_size);
    ++vec->_size;
    return pos;
}

void *vector_erase(struct Vector *vec, void *pos) {
    assert(vec != NULL);
    return vector_erase_interval(vec, pos, (uint8_t *)pos + vec->_elem_size);
}

void *vector_erase_interval(struct Vector *vec, void *first, void *last) {
    assert(vec != NULL);
    if (vec->_data == NULL) {
        assert(first == NULL && last == NULL);
        return NULL;
    }
    vector_free_interval(vec, first, last);
    memmove(first, last, vector_ptr(vec, vec->_size) - (uint8_t *)last);
    size_t count = ((uint8_t *)last - (uint8_t *)first) / vec->_elem_size;
    vec->_size -= count;
    return first;
}

void *vector_push_back(struct Vector *vec, const void *value) {
    assert(vec != NULL);
    return vector_insert(vec, vector_ptr(vec, vec->_size), value);
}

void *vector_emplace_back(struct Vector *vec) {
    assert(vec != NULL);
    return vector_emplace(vec, vector_ptr(vec, vec->_size));
}

void  vector_pop_back(struct Vector *vec) {
    assert(vec != NULL);
    vector_erase(vec, vector_ptr(vec, vec->_size - 1));
}

void vector_clear(struct Vector *vec) {
    assert(vec != NULL);
    vector_erase_interval(vec, vector_ptr(vec, 0), vector_ptr(vec, vec->_size));
}

void free_vector(struct Vector *vec) {
    if (vec == NULL) return;
    vector_clear(vec);
    vector_shrink_to_fit(vec);
    free(vec);
}
