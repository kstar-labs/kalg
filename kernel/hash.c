/* SPDX-License-Identifier: MIT */
#include "kalg/hash.h"

#include "kalg_internal.h"

#define KALG_HASH_MIN_BUCKETS 16U

static kalg_status_t hash_set_alloc(struct kalg_hash *hash,
                                    const struct kalg_allocator *alloc)
{
    if (alloc == NULL) {
        kalg_memset(&hash->alloc, 0, sizeof(hash->alloc));
        return KALG_OK;
    }
    if (!kalg_allocator_valid(alloc))
        return KALG_ERR_INVALID;
    hash->alloc = *alloc;
    return KALG_OK;
}

static kalg_status_t hash_bucket_count(size_t expected, size_t *out)
{
    size_t desired;
    size_t count = KALG_HASH_MIN_BUCKETS;

    if (expected > SIZE_MAX - expected / 3U - 1U)
        return KALG_ERR_OVERFLOW;
    desired = expected + expected / 3U + 1U;
    while (count < desired) {
        if (count > SIZE_MAX / 2U)
            return KALG_ERR_OVERFLOW;
        count *= 2U;
    }
    *out = count;
    return KALG_OK;
}

static bool hash_needs_grow(const struct kalg_hash *hash)
{
    if (hash->bucket_count == 0U)
        return true;
    if (hash->bucket_count > SIZE_MAX / 3U)
        return false;
    return hash->len + 1U > (hash->bucket_count * 3U) / 4U;
}

kalg_status_t kalg_hash_init(struct kalg_hash *hash, kalg_hash_fn hash_fn,
                             kalg_hash_eq_fn eq_fn, void *ctx,
                             const struct kalg_allocator *alloc)
{
    kalg_status_t status;

    if (hash == NULL || hash_fn == NULL || eq_fn == NULL)
        return KALG_ERR_INVALID;
    hash->buckets = NULL;
    hash->bucket_count = 0U;
    hash->len = 0U;
    hash->hash = hash_fn;
    hash->equal = eq_fn;
    hash->ctx = ctx;
    status = hash_set_alloc(hash, alloc);
    if (status != KALG_OK)
        return status;
    return KALG_OK;
}

kalg_status_t kalg_hash_init_buffer(struct kalg_hash *hash,
                                    struct kalg_hlist_head *buckets,
                                    size_t bucket_count,
                                    kalg_hash_fn hash_fn,
                                    kalg_hash_eq_fn eq_fn, void *ctx)
{
    if (hash == NULL || hash_fn == NULL || eq_fn == NULL ||
        (bucket_count != 0U && buckets == NULL))
        return KALG_ERR_INVALID;
    hash->buckets = buckets;
    hash->bucket_count = bucket_count;
    hash->len = 0U;
    hash->hash = hash_fn;
    hash->equal = eq_fn;
    hash->ctx = ctx;
    kalg_memset(&hash->alloc, 0, sizeof(hash->alloc));
    for (size_t i = 0U; i < bucket_count; i++)
        kalg_hlist_head_init(&buckets[i]);
    return KALG_OK;
}

void kalg_hash_clear(struct kalg_hash *hash)
{
    if (hash == NULL)
        return;
    for (size_t i = 0U; i < hash->bucket_count; i++) {
        struct kalg_hlist_node *node = hash->buckets[i].first;

        while (node != NULL) {
            struct kalg_hlist_node *next = node->next;

            node->next = NULL;
            node->pprev = NULL;
            node = next;
        }
        hash->buckets[i].first = NULL;
    }
    hash->len = 0U;
}

void kalg_hash_destroy(struct kalg_hash *hash)
{
    if (hash == NULL)
        return;
    kalg_hash_clear(hash);
    if (kalg_allocator_valid(&hash->alloc) && hash->buckets != NULL) {
        hash->alloc.free(hash->alloc.ctx, hash->buckets,
                         hash->bucket_count * sizeof(struct kalg_hlist_head),
                         sizeof(void *));
    }
    kalg_memset(hash, 0, sizeof(*hash));
}

kalg_status_t kalg_hash_reserve(struct kalg_hash *hash,
                                size_t expected_count)
{
    size_t new_count;
    struct kalg_hlist_head *new_buckets;
    kalg_status_t status;

    if (hash == NULL)
        return KALG_ERR_INVALID;
    if (expected_count == 0U)
        return KALG_OK;
    status = hash_bucket_count(expected_count, &new_count);
    if (status != KALG_OK)
        return status;
    if (new_count <= hash->bucket_count)
        return KALG_OK;
    if (new_count > SIZE_MAX / sizeof(struct kalg_hlist_head))
        return KALG_ERR_OVERFLOW;
    if (!kalg_allocator_valid(&hash->alloc))
        return KALG_ERR_FULL;
    new_buckets = (struct kalg_hlist_head *)hash->alloc.alloc(
        hash->alloc.ctx, new_count * sizeof(struct kalg_hlist_head),
        sizeof(void *));
    if (new_buckets == NULL)
        return KALG_ERR_NOMEM;
    for (size_t i = 0U; i < new_count; i++)
        kalg_hlist_head_init(&new_buckets[i]);
    for (size_t i = 0U; i < hash->bucket_count; i++) {
        struct kalg_hlist_node *node = hash->buckets[i].first;

        while (node != NULL) {
            struct kalg_hlist_node *next = node->next;
            const struct kalg_hash_node *hash_node =
                container_of(node, struct kalg_hash_node, link);
            size_t index = hash_node->hash % new_count;

            node->next = NULL;
            node->pprev = NULL;
            kalg_hlist_head_add_head(&new_buckets[index], node);
            node = next;
        }
    }
    if (hash->buckets != NULL) {
        hash->alloc.free(hash->alloc.ctx, hash->buckets,
                         hash->bucket_count * sizeof(struct kalg_hlist_head),
                         sizeof(void *));
    }
    hash->buckets = new_buckets;
    hash->bucket_count = new_count;
    return KALG_OK;
}

kalg_status_t kalg_hash_insert(struct kalg_hash *hash,
                               struct kalg_hash_node *node)
{
    size_t index;

    if (hash == NULL || node == NULL || hash->hash == NULL ||
        hash->equal == NULL)
        return KALG_ERR_INVALID;
    if (hash_needs_grow(hash)) {
        if (!kalg_allocator_valid(&hash->alloc)) {
            if (hash->bucket_count == 0U)
                return KALG_ERR_FULL;
        } else {
            kalg_status_t status = kalg_hash_reserve(hash, hash->len + 1U);

            if (status != KALG_OK)
                return status;
        }
    }
    if (hash->bucket_count == 0U)
        return KALG_ERR_FULL;
    node->hash = hash->hash(node, hash->ctx);
    index = node->hash % hash->bucket_count;
    {
        struct kalg_hlist_node *cursor = hash->buckets[index].first;

        while (cursor != NULL) {
            if (hash->equal(node,
                            container_of(cursor, struct kalg_hash_node, link),
                            hash->ctx))
                return KALG_ERR_DUPLICATE;
            cursor = cursor->next;
        }
    }
    kalg_hlist_head_add_head(&hash->buckets[index], &node->link);
    hash->len++;
    return KALG_OK;
}

struct kalg_hash_node *kalg_hash_find(const struct kalg_hash *hash,
                                      const struct kalg_hash_node *key)
{
    size_t index;
    struct kalg_hlist_node *cursor;

    if (hash == NULL || key == NULL || hash->hash == NULL ||
        hash->equal == NULL || hash->bucket_count == 0U)
        return NULL;
    index = hash->hash(key, hash->ctx) % hash->bucket_count;
    cursor = hash->buckets[index].first;
    while (cursor != NULL) {
        if (hash->equal(key,
                        container_of(cursor, struct kalg_hash_node, link),
                        hash->ctx))
            return container_of(cursor, struct kalg_hash_node, link);
        cursor = cursor->next;
    }
    return NULL;
}

kalg_status_t kalg_hash_remove(struct kalg_hash *hash,
                               struct kalg_hash_node *node)
{
    size_t index;
    struct kalg_hlist_node *cursor;

    if (hash == NULL || node == NULL || hash->bucket_count == 0U)
        return KALG_ERR_NOT_FOUND;
    index = node->hash % hash->bucket_count;
    cursor = hash->buckets[index].first;
    while (cursor != NULL) {
        if (cursor == &node->link) {
            kalg_hlist_head_del(&node->link);
            hash->len--;
            return KALG_OK;
        }
        cursor = cursor->next;
    }
    return KALG_ERR_NOT_FOUND;
}

size_t kalg_hash_count(const struct kalg_hash *hash)
{
    return hash != NULL ? hash->len : 0U;
}

bool kalg_hash_empty(const struct kalg_hash *hash)
{
    return hash == NULL || hash->len == 0U;
}
