#pragma once
#include <stddef.h>
#include <stdbool.h>

typedef void (*VectorFreeFn)(void *data);

struct Vector;

struct Vector *new_vector(size_t elem_size, VectorFreeFn free_fn);
bool vector_empty(const struct Vector *vec);
size_t vector_size(const struct Vector *vec);
size_t vector_capacity(const struct Vector *vec);
bool vector_resize(struct Vector *vec, size_t size);
bool vector_reserve(struct Vector *vec, size_t capacity);
bool vector_shrink_to_fit(struct Vector *vec);
bool vector_assign(struct Vector *vec, size_t n, const void *value);

void *vector_data(const struct Vector *vec);
void *vector_begin(const struct Vector *vec);
void *vector_end(const struct Vector *vec);
void *vector_front(const struct Vector *vec);
void *vector_back(const struct Vector *vec);
void *vector_get(const struct Vector *vec, size_t index);  // UB if index out of range
void *vector_at(const struct Vector *vec, size_t index);  // return pos or NULL if index out of range
void vector_set(const struct Vector *vec, size_t index, const void *value);  // frees old element before assign, UB if index out of range
void vector_iter_set(const struct Vector *vec, void *pos, const void *value);  // frees old element before assign, UB if index out of range

void *vector_insert(struct Vector *vec, void *pos, const void *value);  // return inserted pos or NULL if failed
void *vector_emplace(struct Vector *vec, void *pos);  // return inserted pos or NULL if failed
void *vector_erase(struct Vector *vec, void *pos);  // return next pos or vector end
void *vector_erase_interval(struct Vector *vec, void *first, void *last);  // return next pos or vector end

void *vector_push_back(struct Vector *vec, const void *value);  // return inserted pos or NULL if failed
void *vector_emplace_back(struct Vector *vec);  // return inserted pos or NULL if failed
void  vector_pop_back(struct Vector *vec);

void vector_clear(struct Vector *vec);
void free_vector(struct Vector *vec);
