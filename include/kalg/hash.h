/* SPDX-License-Identifier: MIT */
#ifndef KALG_HASH_H
#define KALG_HASH_H

#include "alloc.h"
#include "hlist.h"
#include "status.h"

/*
 * The key fields in the user object must stay stable while the node is in the
 * table. KalgHash allows duplicate keys unless the equality callback rejects
 * them.
 */
struct kalg_hash_node {
    struct kalg_hlist_node link;
    uint64_t hash;
};

typedef uint64_t (*kalg_hash_fn)(const struct kalg_hash_node *node,
                                 void *ctx);
typedef bool (*kalg_hash_eq_fn)(const struct kalg_hash_node *a,
                                const struct kalg_hash_node *b, void *ctx);

struct kalg_hash {
    struct kalg_hlist_head *buckets;
    size_t bucket_count;
    size_t len;
    kalg_hash_fn hash;
    kalg_hash_eq_fn equal;
    void *ctx;
    struct kalg_allocator alloc;
};

kalg_status_t kalg_hash_init(struct kalg_hash *hash, kalg_hash_fn hash_fn,
                             kalg_hash_eq_fn eq_fn, void *ctx,
                             const struct kalg_allocator *alloc);
kalg_status_t kalg_hash_init_buffer(struct kalg_hash *hash,
                                    struct kalg_hlist_head *buckets,
                                    size_t bucket_count,
                                    kalg_hash_fn hash_fn,
                                    kalg_hash_eq_fn eq_fn, void *ctx);
void kalg_hash_destroy(struct kalg_hash *hash);
void kalg_hash_clear(struct kalg_hash *hash);
kalg_status_t kalg_hash_reserve(struct kalg_hash *hash,
                                size_t expected_count);
kalg_status_t kalg_hash_insert(struct kalg_hash *hash,
                               struct kalg_hash_node *node);
struct kalg_hash_node *kalg_hash_find(const struct kalg_hash *hash,
                                      const struct kalg_hash_node *key);
kalg_status_t kalg_hash_remove(struct kalg_hash *hash,
                               struct kalg_hash_node *node);
size_t kalg_hash_count(const struct kalg_hash *hash);
bool kalg_hash_empty(const struct kalg_hash *hash);

#endif /* KALG_HASH_H */
