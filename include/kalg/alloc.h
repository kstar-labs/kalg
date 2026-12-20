/* SPDX-License-Identifier: MIT */
#ifndef KALG_ALLOC_H
#define KALG_ALLOC_H

#include "ktypes.h"

/*
 * Optional host allocator.
 *
 * kalg never calls km or any global allocator. Containers copy this structure
 * and use it only when they need to grow. If alloc is NULL, containers operate
 * in fixed-capacity mode using storage supplied by the caller.
 *
 * The allocator implementation owns any locking it needs. kalg does not hold a
 * container lock; callers must respect the allocator's context requirements
 * (for example: do not call a sleeping allocator with interrupts disabled).
 */
struct kalg_allocator {
    void *ctx;
    void *(*alloc)(void *ctx, size_t size, size_t align);
    void (*free)(void *ctx, void *ptr, size_t size, size_t align);
};

static inline bool kalg_allocator_valid(const struct kalg_allocator *alloc)
{
    return alloc != NULL && alloc->alloc != NULL && alloc->free != NULL;
}

static inline bool kalg_allocator_enabled(const struct kalg_allocator *alloc)
{
    return kalg_allocator_valid(alloc);
}

#endif /* KALG_ALLOC_H */
