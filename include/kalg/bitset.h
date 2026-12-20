/* SPDX-License-Identifier: MIT */
#ifndef KALG_BITSET_H
#define KALG_BITSET_H

#include "alloc.h"
#include "status.h"

struct kalg_bitset {
    uint64_t *words;
    size_t bit_count;
    struct kalg_allocator alloc;
};

kalg_status_t kalg_bitset_init(struct kalg_bitset *bitset, size_t bit_count,
                               const struct kalg_allocator *alloc);
kalg_status_t kalg_bitset_init_buffer(struct kalg_bitset *bitset,
                                      uint64_t *words, size_t bit_count);
void kalg_bitset_destroy(struct kalg_bitset *bitset);
kalg_status_t kalg_bitset_reserve(struct kalg_bitset *bitset,
                                  size_t bit_count);
kalg_status_t kalg_bitset_set(struct kalg_bitset *bitset, size_t bit);
kalg_status_t kalg_bitset_clear(struct kalg_bitset *bitset, size_t bit);
bool kalg_bitset_test(const struct kalg_bitset *bitset, size_t bit);
bool kalg_bitset_find_first_set(const struct kalg_bitset *bitset,
                                size_t *bit);
bool kalg_bitset_find_first_clear(const struct kalg_bitset *bitset,
                                  size_t *bit);
size_t kalg_bitset_count(const struct kalg_bitset *bitset);
void kalg_bitset_clear_all(struct kalg_bitset *bitset);
size_t kalg_bitset_bit_count(const struct kalg_bitset *bitset);

#endif /* KALG_BITSET_H */
