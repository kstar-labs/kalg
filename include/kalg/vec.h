/* SPDX-License-Identifier: MIT */
#ifndef KALG_VEC_H
#define KALG_VEC_H

#include "alloc.h"
#include "slice.h"
#include "status.h"

struct kalg_vec {
    uint8_t *data;
    size_t len;
    size_t cap;
    size_t elem_size;
    size_t elem_align;
    struct kalg_allocator alloc;
};

kalg_status_t kalg_vec_init(struct kalg_vec *vec, size_t elem_size,
                            size_t elem_align,
                            const struct kalg_allocator *alloc);
kalg_status_t kalg_vec_init_buffer(struct kalg_vec *vec, size_t elem_size,
                                   size_t elem_align, void *buffer,
                                   size_t cap);
void kalg_vec_destroy(struct kalg_vec *vec);
void kalg_vec_clear(struct kalg_vec *vec);

kalg_status_t kalg_vec_reserve(struct kalg_vec *vec, size_t cap);
kalg_status_t kalg_vec_push(struct kalg_vec *vec, const void *elem);
kalg_status_t kalg_vec_push_unchecked(struct kalg_vec *vec,
                                      const void *elem);
bool kalg_vec_pop(struct kalg_vec *vec, void *out);
bool kalg_vec_remove_swap(struct kalg_vec *vec, size_t index);
void *kalg_vec_at(struct kalg_vec *vec, size_t index);
const void *kalg_vec_cat(const struct kalg_vec *vec, size_t index);
void *kalg_vec_data(struct kalg_vec *vec);
const void *kalg_vec_cdata(const struct kalg_vec *vec);
size_t kalg_vec_len(const struct kalg_vec *vec);
size_t kalg_vec_cap(const struct kalg_vec *vec);
bool kalg_vec_empty(const struct kalg_vec *vec);
struct kalg_slice kalg_vec_as_slice(struct kalg_vec *vec);
struct kalg_cslice kalg_vec_as_cslice(const struct kalg_vec *vec);

#endif /* KALG_VEC_H */
