/* SPDX-License-Identifier: MIT */
#ifndef KALG_HLIST_H
#define KALG_HLIST_H

#include "ktypes.h"

struct kalg_hlist_node {
    struct kalg_hlist_node *next;
    struct kalg_hlist_node **pprev;
};

struct kalg_hlist_head {
    struct kalg_hlist_node *first;
};

struct kalg_hlist {
    struct kalg_hlist_head head;
    size_t len;
};

void kalg_hlist_head_init(struct kalg_hlist_head *head);
bool kalg_hlist_head_empty(const struct kalg_hlist_head *head);
void kalg_hlist_head_add_head(struct kalg_hlist_head *head,
                              struct kalg_hlist_node *node);
void kalg_hlist_head_del(struct kalg_hlist_node *node);

void kalg_hlist_init(struct kalg_hlist *list);
bool kalg_hlist_empty(const struct kalg_hlist *list);
size_t kalg_hlist_len(const struct kalg_hlist *list);
void kalg_hlist_add_head(struct kalg_hlist *list,
                         struct kalg_hlist_node *node);
void kalg_hlist_del(struct kalg_hlist *list,
                    struct kalg_hlist_node *node);
void kalg_hlist_clear(struct kalg_hlist *list);

#define kalg_hlist_for_each(pos, head) \
    for ((pos) = (head)->first; (pos) != NULL; (pos) = (pos)->next)

#endif /* KALG_HLIST_H */
