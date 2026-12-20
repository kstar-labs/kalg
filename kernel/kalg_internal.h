/* SPDX-License-Identifier: MIT */
#ifndef KALG_INTERNAL_H
#define KALG_INTERNAL_H

#include "ktypes.h"

static inline void kalg_memcpy(void *dst, const void *src, size_t len)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;

    for (size_t i = 0U; i < len; i++)
        d[i] = s[i];
}

static inline void kalg_memset(void *dst, uint8_t value, size_t len)
{
    uint8_t *d = (uint8_t *)dst;

    for (size_t i = 0U; i < len; i++)
        d[i] = value;
}

static inline void kalg_memmove(void *dst, const void *src, size_t len)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;

    if (d == s || len == 0U)
        return;
    if (d < s) {
        for (size_t i = 0U; i < len; i++)
            d[i] = s[i];
    } else {
        for (size_t i = len; i > 0U; i--)
            d[i - 1U] = s[i - 1U];
    }
}

static inline bool kalg_mul_overflow(size_t a, size_t b, size_t *out)
{
    size_t value;

    if (__builtin_mul_overflow(a, b, &value))
        return true;
    *out = value;
    return false;
}

static inline void kalg_swap_bytes(uint8_t *a, uint8_t *b, size_t size)
{
    for (size_t i = 0U; i < size; i++) {
        uint8_t tmp = a[i];

        a[i] = b[i];
        b[i] = tmp;
    }
}

#endif /* KALG_INTERNAL_H */
