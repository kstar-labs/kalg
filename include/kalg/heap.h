/* SPDX-License-Identifier: MIT */
#ifndef KALG_HEAP_H
#define KALG_HEAP_H

#include "vec.h"

/*
 * Binary min-heap. compare(a, b, ctx) < 0 means a has higher priority.
 */
struct kalg_heap {
    struct kalg_vec vec;
    int (*compare)(const void *a, const void *b, void *ctx);
    void *ctx;
};

kalg_status_t kalg_heap_init(struct kalg_heap *heap, size_t elem_size,
                             size_t elem_align,
                             int (*compare)(const void *a, const void *b,
                                            void *ctx),
                             void *ctx, const struct kalg_allocator *alloc);
kalg_status_t kalg_heap_init_buffer(struct kalg_heap *heap, size_t elem_size,
                                    size_t elem_align, void *buffer,
                                    size_t cap,
                                    int (*compare)(const void *a,
                                                   const void *b,
                                                   void *ctx),
                                    void *ctx);
void kalg_heap_destroy(struct kalg_heap *heap);
void kalg_heap_clear(struct kalg_heap *heap);
kalg_status_t kalg_heap_push(struct kalg_heap *heap, const void *elem);
kalg_status_t kalg_heap_push_unchecked(struct kalg_heap *heap,
                                       const void *elem);
bool kalg_heap_pop(struct kalg_heap *heap, void *out);
void *kalg_heap_peek(struct kalg_heap *heap);
const void *kalg_heap_cpeek(const struct kalg_heap *heap);
size_t kalg_heap_len(const struct kalg_heap *heap);
bool kalg_heap_empty(const struct kalg_heap *heap);

#endif /* KALG_HEAP_H */
