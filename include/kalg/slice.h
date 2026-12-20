/* SPDX-License-Identifier: MIT */
#ifndef KALG_SLICE_H
#define KALG_SLICE_H

#include "ktypes.h"

struct kalg_slice {
    uint8_t *data;
    size_t len;
};

struct kalg_cslice {
    const uint8_t *data;
    size_t len;
};

static inline struct kalg_slice kalg_slice_make(void *data, size_t len)
{
    struct kalg_slice slice;

    slice.data = (uint8_t *)data;
    slice.len = data != NULL ? len : 0U;
    return slice;
}

static inline struct kalg_cslice kalg_cslice_make(const void *data, size_t len)
{
    struct kalg_cslice slice;

    slice.data = (const uint8_t *)data;
    slice.len = data != NULL ? len : 0U;
    return slice;
}

static inline struct kalg_cslice kalg_slice_const(struct kalg_slice slice)
{
    return kalg_cslice_make(slice.data, slice.len);
}

static inline bool kalg_slice_empty(struct kalg_slice slice)
{
    return slice.data == NULL || slice.len == 0U;
}

static inline bool kalg_cslice_empty(struct kalg_cslice slice)
{
    return slice.data == NULL || slice.len == 0U;
}

static inline bool kalg_slice_sub(struct kalg_slice *out,
                                  struct kalg_slice slice,
                                  size_t offset, size_t len)
{
    if (out == NULL || slice.data == NULL || offset > slice.len ||
        len > slice.len - offset)
        return false;
    out->data = slice.data + offset;
    out->len = len;
    return true;
}

static inline bool kalg_cslice_sub(struct kalg_cslice *out,
                                   struct kalg_cslice slice,
                                   size_t offset, size_t len)
{
    if (out == NULL || slice.data == NULL || offset > slice.len ||
        len > slice.len - offset)
        return false;
    out->data = slice.data + offset;
    out->len = len;
    return true;
}

#endif /* KALG_SLICE_H */
