/* SPDX-License-Identifier: MIT */
#ifndef KALG_RBTREE_H
#define KALG_RBTREE_H

#include "ktypes.h"

struct kalg_rb_node {
    struct kalg_rb_node *parent;
    struct kalg_rb_node *left;
    struct kalg_rb_node *right;
    bool red;
};

/*
 * The tree contains an embedded sentinel node. Do not copy or move an
 * initialized tree; nodes inserted into it point at this sentinel.
 */
struct kalg_rbtree {
    struct kalg_rb_node *root;
    struct kalg_rb_node nil;
    int (*compare)(const struct kalg_rb_node *a,
                   const struct kalg_rb_node *b, void *ctx);
    void *ctx;
    size_t count;
};

void kalg_rbtree_init(struct kalg_rbtree *tree,
                      int (*compare)(const struct kalg_rb_node *a,
                                     const struct kalg_rb_node *b,
                                     void *ctx),
                      void *ctx);
void kalg_rbtree_clear(struct kalg_rbtree *tree);
size_t kalg_rbtree_count(const struct kalg_rbtree *tree);
bool kalg_rbtree_empty(const struct kalg_rbtree *tree);
void kalg_rbtree_insert(struct kalg_rbtree *tree, struct kalg_rb_node *node);
struct kalg_rb_node *kalg_rbtree_find(const struct kalg_rbtree *tree,
                                      const struct kalg_rb_node *key);
void kalg_rbtree_erase(struct kalg_rbtree *tree, struct kalg_rb_node *node);
struct kalg_rb_node *kalg_rbtree_first(const struct kalg_rbtree *tree);
struct kalg_rb_node *kalg_rbtree_last(const struct kalg_rbtree *tree);
struct kalg_rb_node *kalg_rbtree_next(const struct kalg_rbtree *tree,
                                      const struct kalg_rb_node *node);
struct kalg_rb_node *kalg_rbtree_prev(const struct kalg_rbtree *tree,
                                      const struct kalg_rb_node *node);

#define kalg_rbtree_for_each(pos, tree) \
    for ((pos) = kalg_rbtree_first(tree); (pos) != NULL; \
         (pos) = kalg_rbtree_next((tree), (pos)))

#endif /* KALG_RBTREE_H */
