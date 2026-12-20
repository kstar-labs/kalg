/* SPDX-License-Identifier: MIT */
#include "kalg/vec.h"

#include "kalg_internal.h"

static kalg_status_t vec_set_alloc(struct kalg_vec *vec,
                                   const struct kalg_allocator *alloc)
{
    if (alloc == NULL) {
        kalg_memset(&vec->alloc, 0, sizeof(vec->alloc));
        return KALG_OK;
    }
    if (!kalg_allocator_valid(alloc))
        return KALG_ERR_INVALID;
    vec->alloc = *alloc;
    return KALG_OK;
}

kalg_status_t kalg_vec_init(struct kalg_vec *vec, size_t elem_size,
                            size_t elem_align,
                            const struct kalg_allocator *alloc)
{
    kalg_status_t status;

    if (vec == NULL || elem_size == 0U || elem_align == 0U)
        return KALG_ERR_INVALID;
    vec->data = NULL;
    vec->len = 0U;
    vec->cap = 0U;
    vec->elem_size = elem_size;
    vec->elem_align = elem_align;
    status = vec_set_alloc(vec, alloc);
    if (status != KALG_OK)
        return status;
    return KALG_OK;
}

kalg_status_t kalg_vec_init_buffer(struct kalg_vec *vec, size_t elem_size,
                                   size_t elem_align, void *buffer,
                                   size_t cap)
{
    if (vec == NULL || elem_size == 0U || elem_align == 0U)
        return KALG_ERR_INVALID;
    if (cap != 0U && buffer == NULL)
        return KALG_ERR_INVALID;
    vec->data = (uint8_t *)buffer;
    vec->len = 0U;
    vec->cap = cap;
    vec->elem_size = elem_size;
    vec->elem_align = elem_align;
    kalg_memset(&vec->alloc, 0, sizeof(vec->alloc));
    return KALG_OK;
}

void kalg_vec_destroy(struct kalg_vec *vec)
{
    if (vec == NULL)
        return;
    if (kalg_allocator_valid(&vec->alloc) && vec->data != NULL) {
        size_t bytes = 0U;

        (void)kalg_mul_overflow(vec->cap, vec->elem_size, &bytes);
        vec->alloc.free(vec->alloc.ctx, vec->data, bytes,
                        vec->elem_align);
    }
    kalg_memset(vec, 0, sizeof(*vec));
}

void kalg_vec_clear(struct kalg_vec *vec)
{
    if (vec != NULL)
        vec->len = 0U;
}

kalg_status_t kalg_vec_reserve(struct kalg_vec *vec, size_t cap)
{
    uint8_t *data;
    size_t bytes;
    size_t old_bytes = 0U;

    if (vec == NULL)
        return KALG_ERR_INVALID;
    if (cap <= vec->cap)
        return KALG_OK;
    if (!kalg_allocator_valid(&vec->alloc))
        return KALG_ERR_FULL;
    if (kalg_mul_overflow(cap, vec->elem_size, &bytes))
        return KALG_ERR_OVERFLOW;
    data = (uint8_t *)vec->alloc.alloc(vec->alloc.ctx, bytes,
                                       vec->elem_align);
    if (data == NULL)
        return KALG_ERR_NOMEM;
    if (vec->len != 0U) {
        (void)kalg_mul_overflow(vec->len, vec->elem_size, &old_bytes);
        kalg_memcpy(data, vec->data, old_bytes);
    }
    if (vec->data != NULL) {
        (void)kalg_mul_overflow(vec->cap, vec->elem_size, &old_bytes);
        vec->alloc.free(vec->alloc.ctx, vec->data, old_bytes,
                        vec->elem_align);
    }
    vec->data = data;
    vec->cap = cap;
    return KALG_OK;
}

kalg_status_t kalg_vec_push_unchecked(struct kalg_vec *vec,
                                      const void *elem)
{
    if (vec == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    if (vec->len >= vec->cap)
        return KALG_ERR_FULL;
    kalg_memcpy(vec->data + vec->len * vec->elem_size, elem,
                vec->elem_size);
    vec->len++;
    return KALG_OK;
}

kalg_status_t kalg_vec_push(struct kalg_vec *vec, const void *elem)
{
    size_t cap;
    kalg_status_t status;

    if (vec == NULL || elem == NULL)
        return KALG_ERR_INVALID;
    if (vec->len < vec->cap)
        return kalg_vec_push_unchecked(vec, elem);
    if (vec->cap == 0U)
        cap = 4U;
    else if (vec->cap > SIZE_MAX / 2U)
        return KALG_ERR_OVERFLOW;
    else
        cap = vec->cap * 2U;
    status = kalg_vec_reserve(vec, cap);
    if (status != KALG_OK)
        return status;
    return kalg_vec_push_unchecked(vec, elem);
}

bool kalg_vec_remove_swap(struct kalg_vec *vec, size_t index)
{
    if (vec == NULL || index >= vec->len)
        return false;
    vec->len--;
    if (index != vec->len) {
        kalg_memcpy(vec->data + index * vec->elem_size,
                    vec->data + vec->len * vec->elem_size,
                    vec->elem_size);
    }
    return true;
}

bool kalg_vec_pop(struct kalg_vec *vec, void *out)
{
    if (vec == NULL || vec->len == 0U)
        return false;
    vec->len--;
    if (out != NULL)
        kalg_memcpy(out, vec->data + vec->len * vec->elem_size,
                    vec->elem_size);
    return true;
}

void *kalg_vec_at(struct kalg_vec *vec, size_t index)
{
    if (vec == NULL || index >= vec->len)
        return NULL;
    return vec->data + index * vec->elem_size;
}

const void *kalg_vec_cat(const struct kalg_vec *vec, size_t index)
{
    if (vec == NULL || index >= vec->len)
        return NULL;
    return vec->data + index * vec->elem_size;
}

void *kalg_vec_data(struct kalg_vec *vec)
{
    return vec != NULL ? vec->data : NULL;
}

const void *kalg_vec_cdata(const struct kalg_vec *vec)
{
    return vec != NULL ? vec->data : NULL;
}

size_t kalg_vec_len(const struct kalg_vec *vec)
{
    return vec != NULL ? vec->len : 0U;
}

size_t kalg_vec_cap(const struct kalg_vec *vec)
{
    return vec != NULL ? vec->cap : 0U;
}

bool kalg_vec_empty(const struct kalg_vec *vec)
{
    return vec == NULL || vec->len == 0U;
}

struct kalg_slice kalg_vec_as_slice(struct kalg_vec *vec)
{
    size_t bytes = 0U;

    if (vec == NULL)
        return kalg_slice_make(NULL, 0U);
    (void)kalg_mul_overflow(vec->len, vec->elem_size, &bytes);
    return kalg_slice_make(vec->data, bytes);
}

struct kalg_cslice kalg_vec_as_cslice(const struct kalg_vec *vec)
{
    size_t bytes = 0U;

    if (vec == NULL)
        return kalg_cslice_make(NULL, 0U);
    (void)kalg_mul_overflow(vec->len, vec->elem_size, &bytes);
    return kalg_cslice_make(vec->data, bytes);
}
