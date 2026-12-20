/* SPDX-License-Identifier: MIT */
#include "kalg/slist.h"

void kalg_slist_init(struct kalg_slist *list)
{
    if (list == NULL)
        return;
    list->head = NULL;
    list->len = 0U;
}

bool kalg_slist_empty(const struct kalg_slist *list)
{
    return list == NULL || list->head == NULL;
}

size_t kalg_slist_len(const struct kalg_slist *list)
{
    return list != NULL ? list->len : 0U;
}

void kalg_slist_push_front(struct kalg_slist *list,
                           struct kalg_slist_node *node)
{
    if (list == NULL || node == NULL)
        return;
    node->next = list->head;
    list->head = node;
    list->len++;
}

struct kalg_slist_node *kalg_slist_pop_front(struct kalg_slist *list)
{
    struct kalg_slist_node *node;

    if (list == NULL || list->head == NULL)
        return NULL;
    node = list->head;
    list->head = node->next;
    node->next = NULL;
    list->len--;
    return node;
}

void kalg_slist_insert_after(struct kalg_slist *list,
                             struct kalg_slist_node *pos,
                             struct kalg_slist_node *node)
{
    if (list == NULL || pos == NULL || node == NULL)
        return;
    node->next = pos->next;
    pos->next = node;
    list->len++;
}

struct kalg_slist_node *kalg_slist_erase_after(struct kalg_slist *list,
                                               struct kalg_slist_node *pos)
{
    struct kalg_slist_node *node;

    if (list == NULL || pos == NULL || pos->next == NULL)
        return NULL;
    node = pos->next;
    pos->next = node->next;
    node->next = NULL;
    list->len--;
    return node;
}

void kalg_slist_clear(struct kalg_slist *list)
{
    if (list == NULL)
        return;
    list->head = NULL;
    list->len = 0U;
}
