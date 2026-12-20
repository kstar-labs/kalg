/* SPDX-License-Identifier: MIT */
#ifndef KALG_RING_H
#define KALG_RING_H

#include "alloc.h"
#include "status.h"

struct kalg_ring {
    uint8_t *data;
    size_t cap;
    size_t len;
    size_t head;
    size_t elem_size;
    size_t elem_align;
    struct kalg_allocator alloc;
};

kalg_status_t kalg_ring_init(struct kalg_ring *ring, size_t elem_size,
                             size_t elem_align, size_t cap,
                             const struct kalg_allocator *alloc);
kalg_status_t kalg_ring_init_buffer(struct kalg_ring *ring, size_t elem_size,
                                    size_t elem_align, void *buffer,
                                    size_t cap);
void kalg_ring_destroy(struct kalg_ring *ring);
void kalg_ring_clear(struct kalg_ring *ring);

kalg_status_t kalg_ring_reserve(struct kalg_ring *ring, size_t cap);
kalg_status_t kalg_ring_push_back(struct kalg_ring *ring, const void *elem);
kalg_status_t kalg_ring_push_back_unchecked(struct kalg_ring *ring,
                                            const void *elem);
kalg_status_t kalg_ring_push_front(struct kalg_ring *ring, const void *elem);
kalg_status_t kalg_ring_push_front_unchecked(struct kalg_ring *ring,
                                             const void *elem);
bool kalg_ring_pop_back(struct kalg_ring *ring, void *out);
bool kalg_ring_pop_front(struct kalg_ring *ring, void *out);
void *kalg_ring_peek_back(struct kalg_ring *ring);
void *kalg_ring_peek_front(struct kalg_ring *ring);
const void *kalg_ring_cpeek_back(const struct kalg_ring *ring);
const void *kalg_ring_cpeek_front(const struct kalg_ring *ring);
void *kalg_ring_at(struct kalg_ring *ring, size_t index);
const void *kalg_ring_cat(const struct kalg_ring *ring, size_t index);
size_t kalg_ring_len(const struct kalg_ring *ring);
size_t kalg_ring_cap(const struct kalg_ring *ring);
bool kalg_ring_empty(const struct kalg_ring *ring);
bool kalg_ring_full(const struct kalg_ring *ring);

#endif /* KALG_RING_H */
