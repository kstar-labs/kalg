/* SPDX-License-Identifier: MIT */
#include "kalg/rbtree.h"

static bool rb_red(const struct kalg_rbtree *tree,
                   const struct kalg_rb_node *node)
{
    return node != &tree->nil && node->red;
}

static void rb_rotate_left(struct kalg_rbtree *tree,
                           struct kalg_rb_node *node)
{
    struct kalg_rb_node *right = node->right;
    struct kalg_rb_node *parent = node->parent;

    node->right = right->left;
    if (right->left != &tree->nil)
        right->left->parent = node;
    right->parent = parent;
    if (parent == &tree->nil)
        tree->root = right;
    else if (node == parent->left)
        parent->left = right;
    else
        parent->right = right;
    right->left = node;
    node->parent = right;
}

static void rb_rotate_right(struct kalg_rbtree *tree,
                            struct kalg_rb_node *node)
{
    struct kalg_rb_node *left = node->left;
    struct kalg_rb_node *parent = node->parent;

    node->left = left->right;
    if (left->right != &tree->nil)
        left->right->parent = node;
    left->parent = parent;
    if (parent == &tree->nil)
        tree->root = left;
    else if (node == parent->right)
        parent->right = left;
    else
        parent->left = left;
    left->right = node;
    node->parent = left;
}

static struct kalg_rb_node *rb_minimum(const struct kalg_rbtree *tree,
                                       struct kalg_rb_node *node)
{
    while (node->left != &tree->nil)
        node = node->left;
    return node;
}

static struct kalg_rb_node *rb_maximum(const struct kalg_rbtree *tree,
                                       struct kalg_rb_node *node)
{
    while (node->right != &tree->nil)
        node = node->right;
    return node;
}

static void rb_transplant(struct kalg_rbtree *tree,
                          struct kalg_rb_node *from,
                          struct kalg_rb_node *to)
{
    if (from->parent == &tree->nil)
        tree->root = to;
    else if (from == from->parent->left)
        from->parent->left = to;
    else
        from->parent->right = to;
    to->parent = from->parent;
}

void kalg_rbtree_init(struct kalg_rbtree *tree,
                      int (*compare)(const struct kalg_rb_node *a,
                                     const struct kalg_rb_node *b,
                                     void *ctx),
                      void *ctx)
{
    if (tree == NULL)
        return;
    tree->nil.parent = &tree->nil;
    tree->nil.left = &tree->nil;
    tree->nil.right = &tree->nil;
    tree->nil.red = false;
    tree->root = &tree->nil;
    tree->compare = compare;
    tree->ctx = ctx;
    tree->count = 0U;
}

void kalg_rbtree_clear(struct kalg_rbtree *tree)
{
    if (tree == NULL)
        return;
    tree->root = &tree->nil;
    tree->count = 0U;
}

size_t kalg_rbtree_count(const struct kalg_rbtree *tree)
{
    return tree != NULL ? tree->count : 0U;
}

bool kalg_rbtree_empty(const struct kalg_rbtree *tree)
{
    return tree == NULL || tree->root == &tree->nil;
}

void kalg_rbtree_insert(struct kalg_rbtree *tree, struct kalg_rb_node *node)
{
    struct kalg_rb_node *parent;
    struct kalg_rb_node *cursor;
    struct kalg_rb_node *z;
    int comparison = 0;

    if (tree == NULL || node == NULL || tree->compare == NULL)
        return;
    node->left = &tree->nil;
    node->right = &tree->nil;
    node->parent = &tree->nil;
    node->red = true;
    parent = &tree->nil;
    cursor = tree->root;
    while (cursor != &tree->nil) {
        parent = cursor;
        comparison = tree->compare(node, cursor, tree->ctx);
        if (comparison < 0)
            cursor = cursor->left;
        else
            cursor = cursor->right;
    }
    node->parent = parent;
    if (parent == &tree->nil)
        tree->root = node;
    else if (comparison < 0)
        parent->left = node;
    else
        parent->right = node;
    tree->count++;
    z = node;
    while (rb_red(tree, z->parent)) {
        struct kalg_rb_node *up = z->parent;
        struct kalg_rb_node *grand = up->parent;

        if (up == grand->left) {
            struct kalg_rb_node *uncle = grand->right;

            if (rb_red(tree, uncle)) {
                up->red = false;
                uncle->red = false;
                grand->red = true;
                z = grand;
            } else {
                if (z == up->right) {
                    z = up;
                    rb_rotate_left(tree, z);
                    up = z->parent;
                    grand = up->parent;
                }
                up->red = false;
                grand->red = true;
                rb_rotate_right(tree, grand);
            }
        } else {
            struct kalg_rb_node *uncle = grand->left;

            if (rb_red(tree, uncle)) {
                up->red = false;
                uncle->red = false;
                grand->red = true;
                z = grand;
            } else {
                if (z == up->left) {
                    z = up;
                    rb_rotate_right(tree, z);
                    up = z->parent;
                    grand = up->parent;
                }
                up->red = false;
                grand->red = true;
                rb_rotate_left(tree, grand);
            }
        }
    }
    tree->root->red = false;
    tree->nil.red = false;
}

struct kalg_rb_node *kalg_rbtree_find(const struct kalg_rbtree *tree,
                                      const struct kalg_rb_node *key)
{
    struct kalg_rb_node *cursor;

    if (tree == NULL || key == NULL || tree->compare == NULL ||
        tree->root == &tree->nil)
        return NULL;
    cursor = tree->root;
    while (cursor != &tree->nil) {
        int comparison = tree->compare(key, cursor, tree->ctx);

        if (comparison == 0)
            return cursor;
        if (comparison < 0)
            cursor = cursor->left;
        else
            cursor = cursor->right;
    }
    return NULL;
}

static void rb_delete_fixup(struct kalg_rbtree *tree, struct kalg_rb_node *x)
{
    while (x != tree->root && !rb_red(tree, x)) {
        struct kalg_rb_node *parent = x->parent;

        if (x == parent->left) {
            struct kalg_rb_node *sibling = parent->right;

            if (rb_red(tree, sibling)) {
                sibling->red = false;
                parent->red = true;
                rb_rotate_left(tree, parent);
                sibling = parent->right;
            }
            if (!rb_red(tree, sibling->left) &&
                !rb_red(tree, sibling->right)) {
                sibling->red = true;
                x = parent;
            } else {
                if (!rb_red(tree, sibling->right)) {
                    if (sibling->left != &tree->nil)
                        sibling->left->red = false;
                    sibling->red = true;
                    rb_rotate_right(tree, sibling);
                    sibling = parent->right;
                }
                sibling->red = parent->red;
                parent->red = false;
                if (sibling->right != &tree->nil)
                    sibling->right->red = false;
                rb_rotate_left(tree, parent);
                x = tree->root;
            }
        } else {
            struct kalg_rb_node *sibling = parent->left;

            if (rb_red(tree, sibling)) {
                sibling->red = false;
                parent->red = true;
                rb_rotate_right(tree, parent);
                sibling = parent->left;
            }
            if (!rb_red(tree, sibling->left) &&
                !rb_red(tree, sibling->right)) {
                sibling->red = true;
                x = parent;
            } else {
                if (!rb_red(tree, sibling->left)) {
                    if (sibling->right != &tree->nil)
                        sibling->right->red = false;
                    sibling->red = true;
                    rb_rotate_left(tree, sibling);
                    sibling = parent->left;
                }
                sibling->red = parent->red;
                parent->red = false;
                if (sibling->left != &tree->nil)
                    sibling->left->red = false;
                rb_rotate_right(tree, parent);
                x = tree->root;
            }
        }
    }
    x->red = false;
    tree->nil.red = false;
}

void kalg_rbtree_erase(struct kalg_rbtree *tree, struct kalg_rb_node *node)
{
    struct kalg_rb_node *removed;
    struct kalg_rb_node *x;
    bool removed_red;

    if (tree == NULL || node == NULL || tree->root == &tree->nil)
        return;
    removed = node;
    removed_red = removed->red;
    if (node->left == &tree->nil) {
        x = node->right;
        rb_transplant(tree, node, node->right);
    } else if (node->right == &tree->nil) {
        x = node->left;
        rb_transplant(tree, node, node->left);
    } else {
        removed = rb_minimum(tree, node->right);
        removed_red = removed->red;
        x = removed->right;
        if (removed->parent == node) {
            x->parent = removed;
        } else {
            rb_transplant(tree, removed, removed->right);
            removed->right = node->right;
            removed->right->parent = removed;
        }
        rb_transplant(tree, node, removed);
        removed->left = node->left;
        removed->left->parent = removed;
        removed->red = node->red;
    }
    if (!removed_red)
        rb_delete_fixup(tree, x);
    tree->count--;
    node->left = &tree->nil;
    node->right = &tree->nil;
    node->parent = &tree->nil;
    node->red = false;
    tree->nil.red = false;
}

struct kalg_rb_node *kalg_rbtree_first(const struct kalg_rbtree *tree)
{
    if (tree == NULL || tree->root == &tree->nil)
        return NULL;
    return rb_minimum(tree, tree->root);
}

struct kalg_rb_node *kalg_rbtree_last(const struct kalg_rbtree *tree)
{
    if (tree == NULL || tree->root == &tree->nil)
        return NULL;
    return rb_maximum(tree, tree->root);
}

struct kalg_rb_node *kalg_rbtree_next(const struct kalg_rbtree *tree,
                                      const struct kalg_rb_node *node)
{
    const struct kalg_rb_node *cursor;
    const struct kalg_rb_node *parent;

    if (tree == NULL || node == NULL || node == &tree->nil)
        return NULL;
    if (node->right != &tree->nil)
        return rb_minimum(tree, node->right);
    cursor = node;
    parent = node->parent;
    while (parent != &tree->nil && cursor == parent->right) {
        cursor = parent;
        parent = parent->parent;
    }
    return parent == &tree->nil ? NULL : (struct kalg_rb_node *)parent;
}

struct kalg_rb_node *kalg_rbtree_prev(const struct kalg_rbtree *tree,
                                      const struct kalg_rb_node *node)
{
    const struct kalg_rb_node *cursor;
    const struct kalg_rb_node *parent;

    if (tree == NULL || node == NULL || node == &tree->nil)
        return NULL;
    if (node->left != &tree->nil)
        return rb_maximum(tree, node->left);
    cursor = node;
    parent = node->parent;
    while (parent != &tree->nil && cursor == parent->left) {
        cursor = parent;
        parent = parent->parent;
    }
    return parent == &tree->nil ? NULL : (struct kalg_rb_node *)parent;
}
