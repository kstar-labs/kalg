/* SPDX-License-Identifier: MIT */
#ifndef KALG_SLIST_H
#define KALG_SLIST_H

#include "ktypes.h"

struct kalg_slist_node {
    struct kalg_slist_node *next;
};

struct kalg_slist {
    struct kalg_slist_node *head;
    size_t len;
};

void kalg_slist_init(struct kalg_slist *list);
bool kalg_slist_empty(const struct kalg_slist *list);
size_t kalg_slist_len(const struct kalg_slist *list);
void kalg_slist_push_front(struct kalg_slist *list,
                           struct kalg_slist_node *node);
struct kalg_slist_node *kalg_slist_pop_front(struct kalg_slist *list);
void kalg_slist_insert_after(struct kalg_slist *list,
                             struct kalg_slist_node *pos,
                             struct kalg_slist_node *node);
struct kalg_slist_node *kalg_slist_erase_after(struct kalg_slist *list,
                                               struct kalg_slist_node *pos);
void kalg_slist_clear(struct kalg_slist *list);

#define kalg_slist_for_each(pos, list) \
    for ((pos) = (list)->head; (pos) != NULL; (pos) = (pos)->next)

#endif /* KALG_SLIST_H */
