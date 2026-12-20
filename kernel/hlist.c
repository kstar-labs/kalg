/* SPDX-License-Identifier: MIT */
#include "kalg/hlist.h"

void kalg_hlist_head_init(struct kalg_hlist_head *head)
{
    if (head != NULL)
        head->first = NULL;
}

bool kalg_hlist_head_empty(const struct kalg_hlist_head *head)
{
    return head == NULL || head->first == NULL;
}

void kalg_hlist_head_add_head(struct kalg_hlist_head *head,
                              struct kalg_hlist_node *node)
{
    if (head == NULL || node == NULL)
        return;
    node->next = head->first;
    node->pprev = &head->first;
    if (head->first != NULL)
        head->first->pprev = &node->next;
    head->first = node;
}

void kalg_hlist_head_del(struct kalg_hlist_node *node)
{
    if (node == NULL || node->pprev == NULL)
        return;
    *node->pprev = node->next;
    if (node->next != NULL)
        node->next->pprev = node->pprev;
    node->next = NULL;
    node->pprev = NULL;
}

void kalg_hlist_init(struct kalg_hlist *list)
{
    if (list == NULL)
        return;
    list->head.first = NULL;
    list->len = 0U;
}

bool kalg_hlist_empty(const struct kalg_hlist *list)
{
    return list == NULL || list->head.first == NULL;
}

size_t kalg_hlist_len(const struct kalg_hlist *list)
{
    return list != NULL ? list->len : 0U;
}

void kalg_hlist_add_head(struct kalg_hlist *list,
                         struct kalg_hlist_node *node)
{
    if (list == NULL || node == NULL)
        return;
    kalg_hlist_head_add_head(&list->head, node);
    list->len++;
}

void kalg_hlist_del(struct kalg_hlist *list,
                    struct kalg_hlist_node *node)
{
    if (list == NULL || node == NULL || node->pprev == NULL)
        return;
    kalg_hlist_head_del(node);
    list->len--;
}

void kalg_hlist_clear(struct kalg_hlist *list)
{
    struct kalg_hlist_node *node;

    if (list == NULL)
        return;
    node = list->head.first;
    while (node != NULL) {
        struct kalg_hlist_node *next = node->next;

        node->next = NULL;
        node->pprev = NULL;
        node = next;
    }
    list->head.first = NULL;
    list->len = 0U;
}
