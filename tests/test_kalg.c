/* SPDX-License-Identifier: MIT */
#ifdef KALG_SINGLE_HEADER
#include "kalg.h"
#else
#include "kalg/kalg.h"
#endif

extern void host_printf(const char *fmt, ...)
    __attribute__((format(printf, 1, 2)));
extern void kalg_test_fail_after(int calls);
extern int kalg_test_live_blocks(void);
extern void *kalg_test_alloc(void *ctx, size_t size, size_t align);
extern void kalg_test_free(void *ctx, void *ptr, size_t size, size_t align);

static int g_checks;
static int g_failures;

#define CHECK(cond) \
    do { \
        g_checks++; \
        if (!(cond)) { \
            g_failures++; \
            host_printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        } \
    } while (0)

static const struct kalg_allocator g_alloc = {
    .ctx = NULL,
    .alloc = kalg_test_alloc,
    .free = kalg_test_free,
};

static uint32_t g_seed = 0x12345678U;

static uint32_t next_rand(void)
{
    g_seed = g_seed * 1664525U + 1013904223U;
    return g_seed;
}

static void check_no_leaks(void)
{
    CHECK(kalg_test_live_blocks() == 0);
}

static void test_slice(void)
{
    uint8_t buffer[8] = { 0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U };
    struct kalg_slice whole = kalg_slice_make(buffer, sizeof(buffer));
    struct kalg_slice sub;
    struct kalg_cslice cwhole;

    CHECK(whole.data == buffer);
    CHECK(whole.len == sizeof(buffer));
    CHECK(!kalg_slice_empty(whole));
    CHECK(kalg_slice_sub(&sub, whole, 2U, 3U));
    CHECK(sub.data == buffer + 2U);
    CHECK(sub.len == 3U);
    CHECK(!kalg_slice_sub(&sub, whole, 6U, 3U));
    CHECK(!kalg_slice_sub(&sub, whole, 9U, 0U));
    cwhole = kalg_slice_const(whole);
    CHECK(cwhole.data == buffer);
    CHECK(cwhole.len == sizeof(buffer));
    CHECK(kalg_cslice_empty(kalg_cslice_make(NULL, 10U)));
    CHECK(kalg_slice_empty(kalg_slice_make(NULL, 10U)));
    CHECK(kalg_slice_empty(kalg_slice_make(buffer, 0U)));
}

struct slist_item {
    int value;
    struct kalg_slist_node node;
};

static void test_slist(void)
{
    struct slist_item a = { 1, { NULL } };
    struct slist_item b = { 2, { NULL } };
    struct slist_item c = { 3, { NULL } };
    struct kalg_slist list;
    struct kalg_slist_node *node;

    kalg_slist_init(&list);
    CHECK(kalg_slist_empty(&list));
    CHECK(kalg_slist_len(&list) == 0U);
    kalg_slist_push_front(&list, &a.node);
    kalg_slist_push_front(&list, &b.node);
    CHECK(kalg_slist_len(&list) == 2U);
    CHECK(list.head == &b.node);
    CHECK(b.node.next == &a.node);
    node = kalg_slist_pop_front(&list);
    CHECK(node == &b.node);
    CHECK(b.node.next == NULL);
    CHECK(kalg_slist_len(&list) == 1U);
    kalg_slist_insert_after(&list, &a.node, &c.node);
    CHECK(kalg_slist_len(&list) == 2U);
    CHECK(a.node.next == &c.node);
    node = kalg_slist_erase_after(&list, &a.node);
    CHECK(node == &c.node);
    CHECK(c.node.next == NULL);
    CHECK(kalg_slist_len(&list) == 1U);
    node = kalg_slist_pop_front(&list);
    CHECK(node == &a.node);
    CHECK(kalg_slist_empty(&list));
    CHECK(kalg_slist_pop_front(&list) == NULL);
    kalg_slist_push_front(&list, &a.node);
    kalg_slist_clear(&list);
    CHECK(kalg_slist_empty(&list));
    CHECK(kalg_slist_len(&list) == 0U);
}

struct hlist_item {
    int value;
    struct kalg_hlist_node node;
};

static void test_hlist(void)
{
    struct hlist_item a = { 1, { NULL, NULL } };
    struct hlist_item b = { 2, { NULL, NULL } };
    struct hlist_item c = { 3, { NULL, NULL } };
    struct kalg_hlist list;
    struct kalg_hlist_head head;
    struct kalg_hlist_node *node;

    kalg_hlist_init(&list);
    CHECK(kalg_hlist_empty(&list));
    CHECK(kalg_hlist_len(&list) == 0U);
    kalg_hlist_add_head(&list, &a.node);
    kalg_hlist_add_head(&list, &b.node);
    CHECK(kalg_hlist_len(&list) == 2U);
    CHECK(list.head.first == &b.node);
    CHECK(b.node.next == &a.node);
    CHECK(a.node.pprev == &b.node.next);
    kalg_hlist_del(&list, &b.node);
    CHECK(kalg_hlist_len(&list) == 1U);
    CHECK(list.head.first == &a.node);
    CHECK(a.node.pprev == &list.head.first);
    CHECK(b.node.next == NULL);
    CHECK(b.node.pprev == NULL);
    kalg_hlist_del(&list, &b.node);
    CHECK(kalg_hlist_len(&list) == 1U);
    kalg_hlist_add_head(&list, &c.node);
    CHECK(kalg_hlist_len(&list) == 2U);
    CHECK(c.node.next == &a.node);
    kalg_hlist_clear(&list);
    CHECK(kalg_hlist_empty(&list));
    CHECK(kalg_hlist_len(&list) == 0U);
    CHECK(a.node.pprev == NULL);
    CHECK(c.node.pprev == NULL);

    kalg_hlist_head_init(&head);
    CHECK(kalg_hlist_head_empty(&head));
    kalg_hlist_head_add_head(&head, &a.node);
    kalg_hlist_head_add_head(&head, &b.node);
    CHECK(head.first == &b.node);
    CHECK(!kalg_hlist_head_empty(&head));
    kalg_hlist_head_del(&a.node);
    CHECK(head.first == &b.node);
    CHECK(b.node.next == NULL);
    CHECK(a.node.pprev == NULL);
    kalg_hlist_head_del(&b.node);
    CHECK(kalg_hlist_head_empty(&head));
    node = NULL;
    CHECK(node == NULL);
}

struct rb_item {
    int key;
    struct kalg_rb_node node;
};

static int rb_compare(const struct kalg_rb_node *a,
                      const struct kalg_rb_node *b, void *ctx)
{
    const struct rb_item *left = container_of(a, struct rb_item, node);
    const struct rb_item *right = container_of(b, struct rb_item, node);

    (void)ctx;
    if (left->key < right->key)
        return -1;
    if (left->key > right->key)
        return 1;
    return 0;
}

static void check_rb_sorted(const struct kalg_rbtree *tree,
                            const uint8_t *removed, size_t expected)
{
    struct kalg_rb_node *node;
    size_t count = 0U;
    int previous = -1;

    for (node = kalg_rbtree_first(tree); node != NULL;
         node = kalg_rbtree_next(tree, node)) {
        const struct rb_item *item = container_of(node, struct rb_item, node);

        CHECK(item->key >= 0);
        if (count != 0U)
            CHECK(item->key > previous);
        if (removed != NULL)
            CHECK(removed[item->key] == 0U);
        previous = item->key;
        count++;
    }
    CHECK(count == expected);
}

static void test_rbtree(void)
{
    struct rb_item items[128];
    struct rb_item duplicate_items[3];
    struct rb_item missing;
    struct kalg_rbtree tree;
    struct kalg_rb_node *node;
    uint8_t removed[128];
    int order[128];

    for (size_t i = 0U; i < ARRAY_SIZE(items); i++) {
        items[i].key = (int)i;
        items[i].node.parent = NULL;
        items[i].node.left = NULL;
        items[i].node.right = NULL;
        items[i].node.red = false;
        order[i] = (int)i;
        removed[i] = 0U;
    }
    for (size_t i = ARRAY_SIZE(items); i > 1U; i--) {
        size_t j = (size_t)(next_rand() % (uint32_t)i);
        int tmp = order[i - 1U];

        order[i - 1U] = order[j];
        order[j] = tmp;
    }
    kalg_rbtree_init(&tree, rb_compare, NULL);
    CHECK(kalg_rbtree_empty(&tree));
    CHECK(kalg_rbtree_count(&tree) == 0U);
    for (size_t i = 0U; i < ARRAY_SIZE(items); i++) {
        kalg_rbtree_insert(&tree, &items[order[i]].node);
        CHECK(kalg_rbtree_count(&tree) == i + 1U);
    }
    check_rb_sorted(&tree, removed, ARRAY_SIZE(items));
    CHECK(kalg_rbtree_first(&tree) != NULL);
    CHECK(container_of(kalg_rbtree_first(&tree), struct rb_item, node)->key == 0);
    CHECK(container_of(kalg_rbtree_last(&tree), struct rb_item, node)->key == 127);
    CHECK(container_of(kalg_rbtree_prev(&tree, kalg_rbtree_last(&tree)),
                       struct rb_item, node)->key == 126);
    for (size_t i = 0U; i < ARRAY_SIZE(items); i++) {
        struct kalg_rb_node *found = kalg_rbtree_find(&tree, &items[i].node);

        CHECK(found == &items[i].node);
    }
    missing.key = 1000;
    CHECK(kalg_rbtree_find(&tree, &missing.node) == NULL);
    for (size_t i = ARRAY_SIZE(items); i > 1U; i--) {
        size_t j = (size_t)(next_rand() % (uint32_t)i);
        int tmp = order[i - 1U];

        order[i - 1U] = order[j];
        order[j] = tmp;
    }
    for (size_t i = 0U; i < ARRAY_SIZE(items); i++) {
        int key = order[i];

        removed[key] = 1U;
        kalg_rbtree_erase(&tree, &items[key].node);
        CHECK(kalg_rbtree_count(&tree) == ARRAY_SIZE(items) - i - 1U);
        if ((i % 16U) == 0U || i + 1U == ARRAY_SIZE(items))
            check_rb_sorted(&tree, removed, ARRAY_SIZE(items) - i - 1U);
    }
    CHECK(kalg_rbtree_empty(&tree));
    CHECK(kalg_rbtree_first(&tree) == NULL);
    CHECK(kalg_rbtree_last(&tree) == NULL);

    for (size_t i = 0U; i < ARRAY_SIZE(duplicate_items); i++) {
        duplicate_items[i].key = i == 0U ? 1 : (i == 1U ? 1 : 2);
        duplicate_items[i].node.parent = NULL;
        duplicate_items[i].node.left = NULL;
        duplicate_items[i].node.right = NULL;
        duplicate_items[i].node.red = false;
    }
    for (size_t i = 0U; i < ARRAY_SIZE(duplicate_items); i++)
        kalg_rbtree_insert(&tree, &duplicate_items[i].node);
    CHECK(kalg_rbtree_count(&tree) == 3U);
    node = kalg_rbtree_first(&tree);
    CHECK(node != NULL);
    CHECK(container_of(node, struct rb_item, node)->key == 1);
    node = kalg_rbtree_next(&tree, node);
    CHECK(node != NULL);
    CHECK(container_of(node, struct rb_item, node)->key == 1);
    node = kalg_rbtree_next(&tree, node);
    CHECK(node != NULL);
    CHECK(container_of(node, struct rb_item, node)->key == 2);
    kalg_rbtree_erase(&tree, &duplicate_items[1].node);
    CHECK(kalg_rbtree_count(&tree) == 2U);
    check_rb_sorted(&tree, NULL, 2U);

    kalg_rbtree_clear(&tree);
    CHECK(kalg_rbtree_empty(&tree));
    CHECK(kalg_rbtree_count(&tree) == 0U);
    check_no_leaks();
}

static void test_vec(void)
{
    struct kalg_vec vec;
    int storage[4];
    int value;
    struct kalg_slice slice;

    CHECK(kalg_vec_init(&vec, sizeof(int), sizeof(int), &g_alloc) == KALG_OK);
    CHECK(kalg_vec_empty(&vec));
    for (int i = 0; i < 10; i++) {
        value = i;
        CHECK(kalg_vec_push(&vec, &value) == KALG_OK);
        CHECK(kalg_vec_len(&vec) == (size_t)i + 1U);
    }
    for (int i = 0; i < 10; i++) {
        const int *found = (const int *)kalg_vec_cat(&vec, (size_t)i);

        CHECK(found != NULL);
        if (found != NULL)
            CHECK(*found == i);
    }
    slice = kalg_vec_as_slice(&vec);
    CHECK(slice.data == (uint8_t *)kalg_vec_data(&vec));
    CHECK(slice.len == 10U * sizeof(int));
    CHECK(kalg_vec_pop(&vec, &value));
    CHECK(value == 9);
    CHECK(kalg_vec_pop(&vec, NULL));
    CHECK(kalg_vec_len(&vec) == 8U);
    CHECK(kalg_vec_reserve(&vec, 100U) == KALG_OK);
    CHECK(kalg_vec_cap(&vec) >= 100U);
    CHECK(kalg_vec_len(&vec) == 8U);
    CHECK(*(const int *)kalg_vec_cat(&vec, 7U) == 7);

    kalg_test_fail_after(0);
    CHECK(kalg_vec_reserve(&vec, 200U) == KALG_ERR_NOMEM);
    CHECK(kalg_vec_len(&vec) == 8U);
    CHECK(kalg_vec_cap(&vec) >= 100U);
    kalg_test_fail_after(-1);
    value = 99;
    CHECK(kalg_vec_push(&vec, &value) == KALG_OK);
    CHECK(kalg_vec_len(&vec) == 9U);
    CHECK(*(const int *)kalg_vec_cat(&vec, 8U) == 99);
    CHECK(kalg_vec_push_unchecked(&vec, &value) == KALG_OK);
    CHECK(kalg_vec_pop(&vec, &value));
    CHECK(value == 99);
    kalg_vec_clear(&vec);
    CHECK(kalg_vec_empty(&vec));
    kalg_vec_destroy(&vec);
    check_no_leaks();

    {
        struct kalg_vec oom_vec;

        CHECK(kalg_vec_init(&oom_vec, sizeof(int), sizeof(int), &g_alloc) ==
              KALG_OK);
        kalg_test_fail_after(0);
        value = 1;
        CHECK(kalg_vec_push(&oom_vec, &value) == KALG_ERR_NOMEM);
        CHECK(kalg_vec_empty(&oom_vec));
        kalg_test_fail_after(-1);
        CHECK(kalg_vec_push(&oom_vec, &value) == KALG_OK);
        CHECK(kalg_vec_len(&oom_vec) == 1U);
        kalg_vec_destroy(&oom_vec);
        check_no_leaks();
    }

    {
        struct kalg_vec swap_vec;
        int swap_values[5];

        CHECK(kalg_vec_init(&swap_vec, sizeof(int), sizeof(int), &g_alloc) ==
              KALG_OK);
        for (int i = 0; i < 5; i++) {
            swap_values[i] = i;
            CHECK(kalg_vec_push(&swap_vec, &swap_values[i]) == KALG_OK);
        }
        CHECK(kalg_vec_remove_swap(&swap_vec, 1U));
        CHECK(kalg_vec_len(&swap_vec) == 4U);
        CHECK(*(const int *)kalg_vec_cat(&swap_vec, 0U) == 0);
        CHECK(*(const int *)kalg_vec_cat(&swap_vec, 1U) == 4);
        CHECK(*(const int *)kalg_vec_cat(&swap_vec, 2U) == 2);
        CHECK(*(const int *)kalg_vec_cat(&swap_vec, 3U) == 3);
        CHECK(!kalg_vec_remove_swap(&swap_vec, 4U));
        CHECK(kalg_vec_remove_swap(&swap_vec, 3U));
        CHECK(kalg_vec_len(&swap_vec) == 3U);
        CHECK(kalg_vec_remove_swap(&swap_vec, 0U));
        CHECK(kalg_vec_len(&swap_vec) == 2U);
        CHECK(*(const int *)kalg_vec_cat(&swap_vec, 0U) == 2);
        CHECK(*(const int *)kalg_vec_cat(&swap_vec, 1U) == 4);
        kalg_vec_destroy(&swap_vec);
        check_no_leaks();
    }

    CHECK(kalg_vec_init_buffer(&vec, sizeof(int), sizeof(int), storage,
                               ARRAY_SIZE(storage)) == KALG_OK);
    for (int i = 0; i < 4; i++) {
        value = i;
        CHECK(kalg_vec_push_unchecked(&vec, &value) == KALG_OK);
    }
    value = 4;
    CHECK(kalg_vec_push_unchecked(&vec, &value) == KALG_ERR_FULL);
    CHECK(kalg_vec_push(&vec, &value) == KALG_ERR_FULL);
    CHECK(kalg_vec_pop(&vec, &value));
    CHECK(value == 3);
    kalg_vec_destroy(&vec);
    CHECK(kalg_vec_at(&vec, 0U) == NULL);
    check_no_leaks();
}

static void test_ring(void)
{
    struct kalg_ring ring;
    int storage[4];
    int value;

    CHECK(kalg_ring_init(&ring, sizeof(int), sizeof(int), 0U, &g_alloc) ==
          KALG_OK);
    CHECK(kalg_ring_empty(&ring));
    for (int i = 0; i < 3; i++) {
        value = i + 1;
        CHECK(kalg_ring_push_back(&ring, &value) == KALG_OK);
    }
    CHECK(kalg_ring_len(&ring) == 3U);
    CHECK(kalg_ring_pop_front(&ring, &value));
    CHECK(value == 1);
    value = 4;
    CHECK(kalg_ring_push_back(&ring, &value) == KALG_OK);
    value = 0;
    CHECK(kalg_ring_push_front(&ring, &value) == KALG_OK);
    CHECK(kalg_ring_len(&ring) == 4U);
    CHECK(*(const int *)kalg_ring_at(&ring, 0U) == 0);
    CHECK(*(const int *)kalg_ring_at(&ring, 1U) == 2);
    CHECK(*(const int *)kalg_ring_at(&ring, 2U) == 3);
    CHECK(*(const int *)kalg_ring_at(&ring, 3U) == 4);
    CHECK(*(const int *)kalg_ring_peek_front(&ring) == 0);
    CHECK(*(const int *)kalg_ring_peek_back(&ring) == 4);
    value = 5;
    CHECK(kalg_ring_push_front(&ring, &value) == KALG_OK);
    CHECK(kalg_ring_cap(&ring) >= 8U);
    CHECK(*(const int *)kalg_ring_cat(&ring, 0U) == 5);
    CHECK(*(const int *)kalg_ring_cat(&ring, 4U) == 4);
    CHECK(kalg_ring_pop_back(&ring, &value));
    CHECK(value == 4);
    CHECK(kalg_ring_pop_front(&ring, &value));
    CHECK(value == 5);
    CHECK(kalg_ring_len(&ring) == 3U);

    kalg_test_fail_after(0);
    value = 100;
    CHECK(kalg_ring_reserve(&ring, 64U) == KALG_ERR_NOMEM);
    CHECK(kalg_ring_len(&ring) == 3U);
    CHECK(*(const int *)kalg_ring_cat(&ring, 0U) == 0);
    kalg_test_fail_after(-1);
    CHECK(kalg_ring_reserve(&ring, 64U) == KALG_OK);
    CHECK(kalg_ring_len(&ring) == 3U);
    CHECK(*(const int *)kalg_ring_cat(&ring, 0U) == 0);
    kalg_ring_clear(&ring);
    CHECK(kalg_ring_empty(&ring));
    CHECK(kalg_ring_len(&ring) == 0U);
    kalg_ring_destroy(&ring);
    check_no_leaks();

    CHECK(kalg_ring_init_buffer(&ring, sizeof(int), sizeof(int), storage,
                                ARRAY_SIZE(storage)) == KALG_OK);
    for (int i = 0; i < 4; i++) {
        value = i;
        CHECK(kalg_ring_push_back_unchecked(&ring, &value) == KALG_OK);
    }
    value = 4;
    CHECK(kalg_ring_push_back_unchecked(&ring, &value) == KALG_ERR_FULL);
    CHECK(kalg_ring_push_back(&ring, &value) == KALG_ERR_FULL);
    CHECK(kalg_ring_full(&ring));
    CHECK(kalg_ring_pop_front(&ring, &value));
    CHECK(value == 0);
    CHECK(kalg_ring_push_front_unchecked(&ring, &value) == KALG_OK);
    CHECK(*(const int *)kalg_ring_peek_front(&ring) == 0);
    kalg_ring_destroy(&ring);
    CHECK(kalg_ring_len(&ring) == 0U);
    check_no_leaks();
}

static void test_bitset(void)
{
    struct kalg_bitset bitset;
    uint64_t words[2];
    size_t bit = 0U;

    CHECK(kalg_bitset_init(&bitset, 0U, &g_alloc) == KALG_OK);
    CHECK(kalg_bitset_bit_count(&bitset) == 0U);
    CHECK(!kalg_bitset_find_first_set(&bitset, &bit));
    CHECK(kalg_bitset_reserve(&bitset, 100U) == KALG_OK);
    CHECK(kalg_bitset_bit_count(&bitset) == 100U);
    CHECK(kalg_bitset_set(&bitset, 0U) == KALG_OK);
    CHECK(kalg_bitset_set(&bitset, 63U) == KALG_OK);
    CHECK(kalg_bitset_set(&bitset, 64U) == KALG_OK);
    CHECK(kalg_bitset_set(&bitset, 99U) == KALG_OK);
    CHECK(kalg_bitset_count(&bitset) == 4U);
    CHECK(kalg_bitset_test(&bitset, 0U));
    CHECK(kalg_bitset_test(&bitset, 63U));
    CHECK(kalg_bitset_test(&bitset, 64U));
    CHECK(kalg_bitset_test(&bitset, 99U));
    CHECK(!kalg_bitset_test(&bitset, 100U));
    CHECK(kalg_bitset_find_first_set(&bitset, &bit));
    CHECK(bit == 0U);
    CHECK(kalg_bitset_find_first_clear(&bitset, &bit));
    CHECK(bit == 1U || bit == 2U);
    CHECK(kalg_bitset_clear(&bitset, 0U) == KALG_OK);
    CHECK(kalg_bitset_find_first_set(&bitset, &bit));
    CHECK(bit == 63U);
    CHECK(kalg_bitset_set(&bitset, 100U) == KALG_ERR_INVALID);
    CHECK(kalg_bitset_clear(&bitset, 100U) == KALG_ERR_INVALID);

    kalg_test_fail_after(0);
    CHECK(kalg_bitset_reserve(&bitset, 200U) == KALG_ERR_NOMEM);
    CHECK(kalg_bitset_bit_count(&bitset) == 100U);
    CHECK(kalg_bitset_test(&bitset, 99U));
    kalg_test_fail_after(-1);
    CHECK(kalg_bitset_reserve(&bitset, 200U) == KALG_OK);
    CHECK(kalg_bitset_bit_count(&bitset) == 200U);
    CHECK(kalg_bitset_test(&bitset, 99U));
    CHECK(kalg_bitset_count(&bitset) == 3U);
    kalg_bitset_clear_all(&bitset);
    CHECK(kalg_bitset_count(&bitset) == 0U);
    CHECK(!kalg_bitset_find_first_set(&bitset, &bit));
    CHECK(kalg_bitset_find_first_clear(&bitset, &bit));
    CHECK(bit == 0U);
    kalg_bitset_destroy(&bitset);
    check_no_leaks();

    CHECK(kalg_bitset_init_buffer(&bitset, words, 100U) == KALG_OK);
    for (size_t i = 0U; i < 100U; i++)
        CHECK(kalg_bitset_set(&bitset, i) == KALG_OK);
    CHECK(kalg_bitset_count(&bitset) == 100U);
    CHECK(!kalg_bitset_find_first_clear(&bitset, &bit));
    CHECK(kalg_bitset_reserve(&bitset, 200U) == KALG_ERR_FULL);
    kalg_bitset_destroy(&bitset);
    CHECK(kalg_bitset_bit_count(&bitset) == 0U);
    check_no_leaks();

    CHECK(kalg_bitset_init(&bitset, 64U, &g_alloc) == KALG_OK);
    kalg_test_fail_after(0);
    CHECK(kalg_bitset_reserve(&bitset, 128U) == KALG_ERR_NOMEM);
    CHECK(kalg_bitset_bit_count(&bitset) == 64U);
    kalg_test_fail_after(-1);
    CHECK(kalg_bitset_reserve(&bitset, 128U) == KALG_OK);
    kalg_bitset_destroy(&bitset);
    check_no_leaks();
}

static int int_compare(const void *a, const void *b, void *ctx)
{
    int left = *(const int *)a;
    int right = *(const int *)b;

    (void)ctx;
    if (left < right)
        return -1;
    if (left > right)
        return 1;
    return 0;
}

static void test_heap(void)
{
    struct kalg_heap heap;
    int storage[4];
    int values[] = { 5, 1, 4, 2, 3, 0 };
    int value;

    CHECK(kalg_heap_init(&heap, sizeof(int), sizeof(int), int_compare, NULL,
                         &g_alloc) == KALG_OK);
    CHECK(kalg_heap_empty(&heap));
    for (size_t i = 0U; i < ARRAY_SIZE(values); i++)
        CHECK(kalg_heap_push(&heap, &values[i]) == KALG_OK);
    CHECK(kalg_heap_len(&heap) == ARRAY_SIZE(values));
    CHECK(*(const int *)kalg_heap_peek(&heap) == 0);
    for (int expected = 0; expected < 6; expected++) {
        CHECK(kalg_heap_pop(&heap, &value));
        CHECK(value == expected);
    }
    CHECK(kalg_heap_empty(&heap));
    CHECK(!kalg_heap_pop(&heap, &value));
    kalg_heap_destroy(&heap);
    check_no_leaks();

    CHECK(kalg_heap_init(&heap, sizeof(int), sizeof(int), int_compare, NULL,
                         &g_alloc) == KALG_OK);
    kalg_test_fail_after(0);
    value = 7;
    CHECK(kalg_heap_push(&heap, &value) == KALG_ERR_NOMEM);
    CHECK(kalg_heap_empty(&heap));
    kalg_test_fail_after(-1);
    CHECK(kalg_heap_push(&heap, &value) == KALG_OK);
    CHECK(!kalg_heap_empty(&heap));
    kalg_heap_clear(&heap);
    CHECK(kalg_heap_empty(&heap));
    kalg_heap_destroy(&heap);
    check_no_leaks();

    CHECK(kalg_heap_init_buffer(&heap, sizeof(int), sizeof(int), storage,
                                ARRAY_SIZE(storage), int_compare, NULL) ==
          KALG_OK);
    for (int i = 0; i < 4; i++)
        CHECK(kalg_heap_push_unchecked(&heap, &i) == KALG_OK);
    value = 4;
    CHECK(kalg_heap_push_unchecked(&heap, &value) == KALG_ERR_FULL);
    CHECK(kalg_heap_push(&heap, &value) == KALG_ERR_FULL);
    CHECK(kalg_heap_pop(&heap, &value));
    CHECK(value == 0);
    kalg_heap_destroy(&heap);
    check_no_leaks();
}

struct hash_item {
    int key;
    int value;
    struct kalg_hash_node node;
};

static uint64_t hash_key(const struct kalg_hash_node *node, void *ctx)
{
    const struct hash_item *item = container_of(node, struct hash_item, node);
    uint32_t value = (uint32_t)item->key;

    (void)ctx;
    value ^= value >> 16U;
    value *= 0x7feb352dU;
    value ^= value >> 15U;
    return (uint64_t)value;
}

static uint64_t hash_mod4(const struct kalg_hash_node *node, void *ctx)
{
    const struct hash_item *item = container_of(node, struct hash_item, node);

    (void)ctx;
    return (uint64_t)item->key & 3U;
}

static bool hash_equal(const struct kalg_hash_node *a,
                       const struct kalg_hash_node *b, void *ctx)
{
    const struct hash_item *left = container_of(a, struct hash_item, node);
    const struct hash_item *right = container_of(b, struct hash_item, node);

    (void)ctx;
    return left->key == right->key;
}

static void test_hash(void)
{
    struct hash_item items[128];
    struct hash_item duplicate;
    struct hash_item missing;
    struct hash_item extra;
    struct kalg_hash hash;
    struct kalg_hlist_head buckets[8];

    for (size_t i = 0U; i < ARRAY_SIZE(items); i++) {
        items[i].key = (int)i;
        items[i].value = (int)(i * 10U);
        items[i].node.link.next = NULL;
        items[i].node.link.pprev = NULL;
        items[i].node.hash = 0U;
    }
    CHECK(kalg_hash_init(&hash, hash_key, hash_equal, NULL, &g_alloc) ==
          KALG_OK);
    CHECK(kalg_hash_empty(&hash));
    for (size_t i = 0U; i < ARRAY_SIZE(items); i++)
        CHECK(kalg_hash_insert(&hash, &items[i].node) == KALG_OK);
    CHECK(kalg_hash_count(&hash) == ARRAY_SIZE(items));
    for (size_t i = 0U; i < ARRAY_SIZE(items); i++) {
        struct kalg_hash_node *found = kalg_hash_find(&hash, &items[i].node);

        CHECK(found == &items[i].node);
    }
    duplicate.key = 55;
    duplicate.value = 0;
    duplicate.node.link.next = NULL;
    duplicate.node.link.pprev = NULL;
    duplicate.node.hash = 0U;
    CHECK(kalg_hash_insert(&hash, &duplicate.node) == KALG_ERR_DUPLICATE);
    CHECK(kalg_hash_count(&hash) == ARRAY_SIZE(items));
    missing.key = 1000;
    missing.node.link.next = NULL;
    missing.node.link.pprev = NULL;
    missing.node.hash = 0U;
    CHECK(kalg_hash_find(&hash, &missing.node) == NULL);
    CHECK(kalg_hash_remove(&hash, &missing.node) == KALG_ERR_NOT_FOUND);
    for (size_t i = 0U; i < ARRAY_SIZE(items); i += 2U) {
        CHECK(kalg_hash_remove(&hash, &items[i].node) == KALG_OK);
        CHECK(kalg_hash_find(&hash, &items[i].node) == NULL);
    }
    CHECK(kalg_hash_count(&hash) == ARRAY_SIZE(items) / 2U);
    for (size_t i = 1U; i < ARRAY_SIZE(items); i += 2U)
        CHECK(kalg_hash_find(&hash, &items[i].node) == &items[i].node);
    kalg_hash_clear(&hash);
    CHECK(kalg_hash_empty(&hash));
    CHECK(kalg_hash_count(&hash) == 0U);
    CHECK(kalg_hash_insert(&hash, &items[1].node) == KALG_OK);
    CHECK(kalg_hash_count(&hash) == 1U);
    kalg_hash_destroy(&hash);
    check_no_leaks();

    for (size_t i = 0U; i < 16U; i++) {
        items[i].key = (int)i;
        items[i].value = (int)i;
        items[i].node.link.next = NULL;
        items[i].node.link.pprev = NULL;
        items[i].node.hash = 0U;
    }
    CHECK(kalg_hash_init_buffer(&hash, buckets, ARRAY_SIZE(buckets), hash_mod4,
                                hash_equal, NULL) == KALG_OK);
    CHECK(kalg_hash_empty(&hash));
    for (size_t i = 0U; i < 16U; i++)
        CHECK(kalg_hash_insert(&hash, &items[i].node) == KALG_OK);
    CHECK(kalg_hash_count(&hash) == 16U);
    for (size_t i = 0U; i < 16U; i++)
        CHECK(kalg_hash_find(&hash, &items[i].node) == &items[i].node);
    CHECK(kalg_hash_remove(&hash, &items[7].node) == KALG_OK);
    CHECK(kalg_hash_find(&hash, &items[7].node) == NULL);
    CHECK(kalg_hash_count(&hash) == 15U);
    CHECK(kalg_hash_reserve(&hash, 100U) == KALG_ERR_FULL);
    kalg_hash_destroy(&hash);
    check_no_leaks();

    {
        struct kalg_hash growing;
        struct hash_item grow_items[13];

        for (size_t i = 0U; i < ARRAY_SIZE(grow_items); i++) {
            grow_items[i].key = (int)i;
            grow_items[i].value = 0;
            grow_items[i].node.link.next = NULL;
            grow_items[i].node.link.pprev = NULL;
            grow_items[i].node.hash = 0U;
        }
        CHECK(kalg_hash_init(&growing, hash_key, hash_equal, NULL, &g_alloc) ==
              KALG_OK);
        for (size_t i = 0U; i < 12U; i++)
            CHECK(kalg_hash_insert(&growing, &grow_items[i].node) == KALG_OK);
        CHECK(kalg_hash_count(&growing) == 12U);
        kalg_test_fail_after(0);
        CHECK(kalg_hash_insert(&growing, &grow_items[12].node) ==
              KALG_ERR_NOMEM);
        CHECK(kalg_hash_count(&growing) == 12U);
        CHECK(kalg_hash_find(&growing, &grow_items[12].node) == NULL);
        kalg_test_fail_after(-1);
        CHECK(kalg_hash_insert(&growing, &grow_items[12].node) == KALG_OK);
        CHECK(kalg_hash_count(&growing) == 13U);
        kalg_hash_destroy(&growing);
    }
    check_no_leaks();

    {
        struct kalg_hash no_memory;

        CHECK(kalg_hash_init(&no_memory, hash_key, hash_equal, NULL, &g_alloc) ==
              KALG_OK);
        extra.key = 2000;
        extra.value = 0;
        extra.node.link.next = NULL;
        extra.node.link.pprev = NULL;
        extra.node.hash = 0U;
        kalg_test_fail_after(0);
        CHECK(kalg_hash_insert(&no_memory, &extra.node) == KALG_ERR_NOMEM);
        CHECK(kalg_hash_count(&no_memory) == 0U);
        kalg_test_fail_after(-1);
        CHECK(kalg_hash_insert(&no_memory, &extra.node) == KALG_OK);
        CHECK(kalg_hash_count(&no_memory) == 1U);
        kalg_hash_destroy(&no_memory);
    }
    check_no_leaks();

    {
        struct kalg_hash fixed_empty;

        CHECK(kalg_hash_init(&fixed_empty, hash_key, hash_equal, NULL, NULL) ==
              KALG_OK);
        extra.node.hash = 0U;
        extra.node.link.next = NULL;
        extra.node.link.pprev = NULL;
        CHECK(kalg_hash_insert(&fixed_empty, &extra.node) == KALG_ERR_FULL);
        CHECK(kalg_hash_count(&fixed_empty) == 0U);
        kalg_hash_destroy(&fixed_empty);
    }
    check_no_leaks();
}

int kalg_test_main(void)
{
    test_slice();
    test_slist();
    test_hlist();
    test_rbtree();
    test_vec();
    test_ring();
    test_bitset();
    test_heap();
    test_hash();
    host_printf("kalg: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures != 0;
}
