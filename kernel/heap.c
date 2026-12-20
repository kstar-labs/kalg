/* SPDX-License-Identifier: MIT */
#include "kalg/heap.h"

#include "kalg_internal.h"

static void heap_sift_up(struct kalg_heap *heap, size_t index)
{
    while (index > 0U) {
        size_t parent = (index - 1U) / 2U;
        uint8_t *node = (uint8_t *)kalg_vec_at(&heap->vec, index);
        uint8_t *parent_node = (uint8_t *)kalg_vec_at(&heap->vec, parent);

        if (heap->compare(node, parent_node, heap->ctx) >= 0)
            break;
        kalg_swap_bytes(node, parent_node, heap->vec.elem_size);
        index = parent;
    }
}

static void heap_sift_down(struct kalg_heap *heap, size_t index)
{
    size_t len = heap->vec.len;

    for (;;) {
        size_t left = index * 2U + 1U;
        size_t right = left + 1U;
        size_t best = left;
        uint8_t *node;
        uint8_t *best_node;

        if (left >= len)
            break;
        if (right < len &&
            heap->compare(kalg_vec_cat(&heap->vec, right),
                          kalg_vec_cat(&heap->vec, left),
                          heap->ctx) < 0)
            best = right;
        node = (uint8_t *)kalg_vec_at(&heap->vec, index);
        best_node = (uint8_t *)kalg_vec_at(&heap->vec, best);
        if (heap->compare(best_node, node, heap->ctx) >= 0)
            break;
        kalg_swap_bytes(node, best_node, heap->vec.elem_size);
        index = best;
    }
}

kalg_status_t kalg_heap_init(struct kalg_heap *heap, size_t elem_size,
                             size_t elem_align,
                             int (*compare)(const void *a, const void *b,
                                            void *ctx),
                             void *ctx, const struct kalg_allocator *alloc)
{
    kalg_status_t status;

    if (heap == NULL || compare == NULL)
        return KALG_ERR_INVALID;
    status = kalg_vec_init(&heap->vec, elem_size, elem_align, alloc);
    if (status != KALG_OK)
        return status;
    heap->compare = compare;
    heap->ctx = ctx;
    return KALG_OK;
}

kalg_status_t kalg_heap_init_buffer(struct kalg_heap *heap, size_t elem_size,
                                    size_t elem_align, void *buffer,
                                    size_t cap,
                                    int (*compare)(const void *a,
                                                   const void *b,
                                                   void *ctx),
                                    void *ctx)
{
    kalg_status_t status;

    if (heap == NULL || compare == NULL)
        return KALG_ERR_INVALID;
    status = kalg_vec_init_buffer(&heap->vec, elem_size, elem_align, buffer,
                                  cap);
    if (status != KALG_OK)
        return status;
    heap->compare = compare;
    heap->ctx = ctx;
    return KALG_OK;
}

void kalg_heap_destroy(struct kalg_heap *heap)
{
    if (heap == NULL)
        return;
    kalg_vec_destroy(&heap->vec);
    heap->compare = NULL;
    heap->ctx = NULL;
}

void kalg_heap_clear(struct kalg_heap *heap)
{
    if (heap != NULL)
        kalg_vec_clear(&heap->vec);
}

kalg_status_t kalg_heap_push(struct kalg_heap *heap, const void *elem)
{
    kalg_status_t status;

    if (heap == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    status = kalg_vec_push(&heap->vec, elem);
    if (status != KALG_OK)
        return status;
    heap_sift_up(heap, heap->vec.len - 1U);
    return KALG_OK;
}

kalg_status_t kalg_heap_push_unchecked(struct kalg_heap *heap,
                                       const void *elem)
{
    kalg_status_t status;

    if (heap == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    status = kalg_vec_push_unchecked(&heap->vec, elem);
    if (status != KALG_OK)
        return status;
    heap_sift_up(heap, heap->vec.len - 1U);
    return KALG_OK;
}

bool kalg_heap_pop(struct kalg_heap *heap, void *out)
{
    uint8_t *root;
    uint8_t *last;
    size_t elem_size;

    if (heap == NULL || heap->vec.len == 0U)
        return false;
    elem_size = heap->vec.elem_size;
    root = (uint8_t *)kalg_vec_at(&heap->vec, 0U);
    if (out != NULL)
        kalg_memcpy(out, root, elem_size);
    if (heap->vec.len == 1U) {
        (void)kalg_vec_pop(&heap->vec, NULL);
        return true;
    }
    last = (uint8_t *)kalg_vec_at(&heap->vec, heap->vec.len - 1U);
    kalg_memcpy(root, last, elem_size);
    (void)kalg_vec_pop(&heap->vec, NULL);
    heap_sift_down(heap, 0U);
    return true;
}

void *kalg_heap_peek(struct kalg_heap *heap)
{
    if (heap == NULL || heap->vec.len == 0U)
        return NULL;
    return kalg_vec_at(&heap->vec, 0U);
}

const void *kalg_heap_cpeek(const struct kalg_heap *heap)
{
    if (heap == NULL || heap->vec.len == 0U)
        return NULL;
    return kalg_vec_cat(&heap->vec, 0U);
}

size_t kalg_heap_len(const struct kalg_heap *heap)
{
    return heap != NULL ? kalg_vec_len(&heap->vec) : 0U;
}

bool kalg_heap_empty(const struct kalg_heap *heap)
{
    return heap == NULL || kalg_vec_empty(&heap->vec);
}
