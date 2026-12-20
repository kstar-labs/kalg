/* SPDX-License-Identifier: MIT */
#include "kalg/ring.h"

#include "kalg_internal.h"

static kalg_status_t ring_set_alloc(struct kalg_ring *ring,
                                    const struct kalg_allocator *alloc)
{
    if (alloc == NULL) {
        kalg_memset(&ring->alloc, 0, sizeof(ring->alloc));
        return KALG_OK;
    }
    if (!kalg_allocator_valid(alloc))
        return KALG_ERR_INVALID;
    ring->alloc = *alloc;
    return KALG_OK;
}

kalg_status_t kalg_ring_init(struct kalg_ring *ring, size_t elem_size,
                             size_t elem_align, size_t cap,
                             const struct kalg_allocator *alloc)
{
    size_t bytes;
    kalg_status_t status;

    if (ring == NULL || elem_size == 0U || elem_align == 0U)
        return KALG_ERR_INVALID;
    ring->data = NULL;
    ring->cap = 0U;
    ring->len = 0U;
    ring->head = 0U;
    ring->elem_size = elem_size;
    ring->elem_align = elem_align;
    status = ring_set_alloc(ring, alloc);
    if (status != KALG_OK)
        return status;
    if (cap == 0U)
        return KALG_OK;
    if (!kalg_allocator_valid(&ring->alloc))
        return KALG_ERR_INVALID;
    if (kalg_mul_overflow(cap, elem_size, &bytes))
        return KALG_ERR_OVERFLOW;
    ring->data = (uint8_t *)ring->alloc.alloc(ring->alloc.ctx, bytes,
                                              elem_align);
    if (ring->data == NULL)
        return KALG_ERR_NOMEM;
    ring->cap = cap;
    return KALG_OK;
}

kalg_status_t kalg_ring_init_buffer(struct kalg_ring *ring, size_t elem_size,
                                    size_t elem_align, void *buffer,
                                    size_t cap)
{
    if (ring == NULL || elem_size == 0U || elem_align == 0U ||
        (cap != 0U && buffer == NULL))
        return KALG_ERR_INVALID;
    ring->data = (uint8_t *)buffer;
    ring->cap = cap;
    ring->len = 0U;
    ring->head = 0U;
    ring->elem_size = elem_size;
    ring->elem_align = elem_align;
    kalg_memset(&ring->alloc, 0, sizeof(ring->alloc));
    return KALG_OK;
}

void kalg_ring_destroy(struct kalg_ring *ring)
{
    if (ring == NULL)
        return;
    if (kalg_allocator_valid(&ring->alloc) && ring->data != NULL) {
        size_t bytes = 0U;

        (void)kalg_mul_overflow(ring->cap, ring->elem_size, &bytes);
        ring->alloc.free(ring->alloc.ctx, ring->data, bytes,
                         ring->elem_align);
    }
    kalg_memset(ring, 0, sizeof(*ring));
}

void kalg_ring_clear(struct kalg_ring *ring)
{
    if (ring == NULL)
        return;
    ring->len = 0U;
    ring->head = 0U;
}

kalg_status_t kalg_ring_reserve(struct kalg_ring *ring, size_t cap)
{
    uint8_t *data;
    size_t bytes;
    size_t old_bytes = 0U;

    if (ring == NULL)
        return KALG_ERR_INVALID;
    if (cap <= ring->cap)
        return KALG_OK;
    if (!kalg_allocator_valid(&ring->alloc))
        return KALG_ERR_FULL;
    if (kalg_mul_overflow(cap, ring->elem_size, &bytes))
        return KALG_ERR_OVERFLOW;
    data = (uint8_t *)ring->alloc.alloc(ring->alloc.ctx, bytes,
                                        ring->elem_align);
    if (data == NULL)
        return KALG_ERR_NOMEM;
    for (size_t i = 0U; i < ring->len; i++) {
        size_t old_index = (ring->head + i) % ring->cap;

        kalg_memcpy(data + i * ring->elem_size,
                    ring->data + old_index * ring->elem_size,
                    ring->elem_size);
    }
    if (ring->data != NULL) {
        (void)kalg_mul_overflow(ring->cap, ring->elem_size, &old_bytes);
        ring->alloc.free(ring->alloc.ctx, ring->data, old_bytes,
                         ring->elem_align);
    }
    ring->data = data;
    ring->cap = cap;
    ring->head = 0U;
    return KALG_OK;
}

static kalg_status_t ring_grow(struct kalg_ring *ring)
{
    size_t cap;

    if (ring->cap == 0U)
        cap = 4U;
    else if (ring->cap > SIZE_MAX / 2U)
        return KALG_ERR_OVERFLOW;
    else
        cap = ring->cap * 2U;
    return kalg_ring_reserve(ring, cap);
}

kalg_status_t kalg_ring_push_back_unchecked(struct kalg_ring *ring,
                                            const void *elem)
{
    size_t index;

    if (ring == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    if (ring->len >= ring->cap)
        return KALG_ERR_FULL;
    index = (ring->head + ring->len) % ring->cap;
    kalg_memcpy(ring->data + index * ring->elem_size, elem,
                ring->elem_size);
    ring->len++;
    return KALG_OK;
}

kalg_status_t kalg_ring_push_back(struct kalg_ring *ring, const void *elem)
{
    kalg_status_t status;

    if (ring == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    if (ring->len >= ring->cap) {
        status = ring_grow(ring);
        if (status != KALG_OK)
            return status;
    }
    return kalg_ring_push_back_unchecked(ring, elem);
}

kalg_status_t kalg_ring_push_front_unchecked(struct kalg_ring *ring,
                                             const void *elem)
{
    size_t index;

    if (ring == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    if (ring->len >= ring->cap)
        return KALG_ERR_FULL;
    index = (ring->head + ring->cap - 1U) % ring->cap;
    kalg_memcpy(ring->data + index * ring->elem_size, elem,
                ring->elem_size);
    ring->head = index;
    ring->len++;
    return KALG_OK;
}

kalg_status_t kalg_ring_push_front(struct kalg_ring *ring, const void *elem)
{
    kalg_status_t status;

    if (ring == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    if (ring->len >= ring->cap) {
        status = ring_grow(ring);
        if (status != KALG_OK)
            return status;
    }
    return kalg_ring_push_front_unchecked(ring, elem);
}

bool kalg_ring_pop_back(struct kalg_ring *ring, void *out)
{
    size_t index;

    if (ring == NULL || ring->len == 0U)
        return false;
    index = (ring->head + ring->len - 1U) % ring->cap;
    if (out != NULL)
        kalg_memcpy(out, ring->data + index * ring->elem_size,
                    ring->elem_size);
    ring->len--;
    if (ring->len == 0U)
        ring->head = 0U;
    return true;
}

bool kalg_ring_pop_front(struct kalg_ring *ring, void *out)
{
    if (ring == NULL || ring->len == 0U)
        return false;
    if (out != NULL)
        kalg_memcpy(out, ring->data + ring->head * ring->elem_size,
                    ring->elem_size);
    ring->head = (ring->head + 1U) % ring->cap;
    ring->len--;
    if (ring->len == 0U)
        ring->head = 0U;
    return true;
}

void *kalg_ring_peek_back(struct kalg_ring *ring)
{
    size_t index;

    if (ring == NULL || ring->len == 0U)
        return NULL;
    index = (ring->head + ring->len - 1U) % ring->cap;
    return ring->data + index * ring->elem_size;
}

void *kalg_ring_peek_front(struct kalg_ring *ring)
{
    if (ring == NULL || ring->len == 0U)
        return NULL;
    return ring->data + ring->head * ring->elem_size;
}

const void *kalg_ring_cpeek_back(const struct kalg_ring *ring)
{
    size_t index;

    if (ring == NULL || ring->len == 0U)
        return NULL;
    index = (ring->head + ring->len - 1U) % ring->cap;
    return ring->data + index * ring->elem_size;
}

const void *kalg_ring_cpeek_front(const struct kalg_ring *ring)
{
    if (ring == NULL || ring->len == 0U)
        return NULL;
    return ring->data + ring->head * ring->elem_size;
}

void *kalg_ring_at(struct kalg_ring *ring, size_t index)
{
    size_t position;

    if (ring == NULL || index >= ring->len)
        return NULL;
    position = (ring->head + index) % ring->cap;
    return ring->data + position * ring->elem_size;
}

const void *kalg_ring_cat(const struct kalg_ring *ring, size_t index)
{
    size_t position;

    if (ring == NULL || index >= ring->len)
        return NULL;
    position = (ring->head + index) % ring->cap;
    return ring->data + position * ring->elem_size;
}

size_t kalg_ring_len(const struct kalg_ring *ring)
{
    return ring != NULL ? ring->len : 0U;
}

size_t kalg_ring_cap(const struct kalg_ring *ring)
{
    return ring != NULL ? ring->cap : 0U;
}

bool kalg_ring_empty(const struct kalg_ring *ring)
{
    return ring == NULL || ring->len == 0U;
}

bool kalg_ring_full(const struct kalg_ring *ring)
{
    return ring == NULL || ring->len == ring->cap;
}
