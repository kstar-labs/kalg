/* SPDX-License-Identifier: MIT */
#include "kalg/bitset.h"

#include "kalg_internal.h"

static size_t bitset_word_count(size_t bit_count)
{
    return (bit_count + 63U) / 64U;
}

static kalg_status_t bitset_set_alloc(struct kalg_bitset *bitset,
                                      const struct kalg_allocator *alloc)
{
    if (alloc == NULL) {
        kalg_memset(&bitset->alloc, 0, sizeof(bitset->alloc));
        return KALG_OK;
    }
    if (!kalg_allocator_valid(alloc))
        return KALG_ERR_INVALID;
    bitset->alloc = *alloc;
    return KALG_OK;
}

kalg_status_t kalg_bitset_init(struct kalg_bitset *bitset, size_t bit_count,
                               const struct kalg_allocator *alloc)
{
    size_t words = bitset_word_count(bit_count);
    size_t bytes = words * sizeof(uint64_t);
    kalg_status_t status;

    if (bitset == NULL || bit_count > SIZE_MAX - 63U)
        return KALG_ERR_INVALID;
    bitset->words = NULL;
    bitset->bit_count = 0U;
    status = bitset_set_alloc(bitset, alloc);
    if (status != KALG_OK)
        return status;
    if (words == 0U) {
        bitset->bit_count = bit_count;
        return KALG_OK;
    }
    if (!kalg_allocator_valid(&bitset->alloc))
        return KALG_ERR_INVALID;
    bitset->words = (uint64_t *)bitset->alloc.alloc(bitset->alloc.ctx,
                                                    bytes, 8U);
    if (bitset->words == NULL)
        return KALG_ERR_NOMEM;
    kalg_memset(bitset->words, 0, bytes);
    bitset->bit_count = bit_count;
    return KALG_OK;
}

kalg_status_t kalg_bitset_init_buffer(struct kalg_bitset *bitset,
                                      uint64_t *words, size_t bit_count)
{
    size_t word_count = bitset_word_count(bit_count);

    if (bitset == NULL || bit_count > SIZE_MAX - 63U ||
        (word_count != 0U && words == NULL))
        return KALG_ERR_INVALID;
    bitset->words = words;
    bitset->bit_count = bit_count;
    kalg_memset(&bitset->alloc, 0, sizeof(bitset->alloc));
    if (words != NULL)
        kalg_memset(words, 0, word_count * sizeof(uint64_t));
    return KALG_OK;
}

void kalg_bitset_destroy(struct kalg_bitset *bitset)
{
    if (bitset == NULL)
        return;
    if (kalg_allocator_valid(&bitset->alloc) && bitset->words != NULL) {
        size_t words = bitset_word_count(bitset->bit_count);

        bitset->alloc.free(bitset->alloc.ctx, bitset->words,
                           words * sizeof(uint64_t), 8U);
    }
    kalg_memset(bitset, 0, sizeof(*bitset));
}

kalg_status_t kalg_bitset_reserve(struct kalg_bitset *bitset,
                                  size_t bit_count)
{
    size_t old_words;
    size_t new_words;
    uint64_t *words;

    if (bitset == NULL || bit_count > SIZE_MAX - 63U)
        return KALG_ERR_INVALID;
    if (bit_count <= bitset->bit_count)
        return KALG_OK;
    if (!kalg_allocator_valid(&bitset->alloc))
        return KALG_ERR_FULL;
    old_words = bitset_word_count(bitset->bit_count);
    new_words = bitset_word_count(bit_count);
    words = (uint64_t *)bitset->alloc.alloc(
        bitset->alloc.ctx, new_words * sizeof(uint64_t), 8U);
    if (words == NULL)
        return KALG_ERR_NOMEM;
    kalg_memset(words, 0, new_words * sizeof(uint64_t));
    if (bitset->words != NULL && old_words != 0U)
        kalg_memcpy(words, bitset->words, old_words * sizeof(uint64_t));
    if (bitset->words != NULL)
        bitset->alloc.free(bitset->alloc.ctx, bitset->words,
                           old_words * sizeof(uint64_t), 8U);
    bitset->words = words;
    bitset->bit_count = bit_count;
    return KALG_OK;
}

kalg_status_t kalg_bitset_set(struct kalg_bitset *bitset, size_t bit)
{
    if (bitset == NULL || bit >= bitset->bit_count)
        return KALG_ERR_INVALID;
    bitset->words[bit / 64U] |= (uint64_t)1U << (bit % 64U);
    return KALG_OK;
}

kalg_status_t kalg_bitset_clear(struct kalg_bitset *bitset, size_t bit)
{
    if (bitset == NULL || bit >= bitset->bit_count)
        return KALG_ERR_INVALID;
    bitset->words[bit / 64U] &= ~((uint64_t)1U << (bit % 64U));
    return KALG_OK;
}

bool kalg_bitset_test(const struct kalg_bitset *bitset, size_t bit)
{
    if (bitset == NULL || bit >= bitset->bit_count)
        return false;
    return (bitset->words[bit / 64U] &
            ((uint64_t)1U << (bit % 64U))) != 0U;
}

static size_t bitset_ctz64(uint64_t word)
{
    size_t bit = 0U;

    while ((word & 1U) == 0U) {
        word >>= 1U;
        bit++;
    }
    return bit;
}

static size_t bitset_popcount64(uint64_t word)
{
    size_t count = 0U;

    while (word != 0U) {
        count += (size_t)(word & 1U);
        word >>= 1U;
    }
    return count;
}

static bool bitset_find(const struct kalg_bitset *bitset, bool want_clear,
                        size_t *out)
{
    size_t words;

    if (bitset == NULL || out == NULL || bitset->bit_count == 0U)
        return false;
    words = bitset_word_count(bitset->bit_count);
    for (size_t i = 0U; i < words; i++) {
        uint64_t word = bitset->words[i];

        if (i + 1U == words && (bitset->bit_count % 64U) != 0U) {
            uint64_t mask = ((uint64_t)1U << (bitset->bit_count % 64U)) - 1U;

            if (want_clear)
                word = (~word) & mask;
            else
                word &= mask;
        } else if (want_clear) {
            word = ~word;
        }
        if (word != 0U) {
            size_t bit = i * 64U + bitset_ctz64(word);

            if (bit < bitset->bit_count) {
                *out = bit;
                return true;
            }
        }
    }
    return false;
}

bool kalg_bitset_find_first_set(const struct kalg_bitset *bitset,
                                size_t *bit)
{
    return bitset_find(bitset, false, bit);
}

bool kalg_bitset_find_first_clear(const struct kalg_bitset *bitset,
                                  size_t *bit)
{
    return bitset_find(bitset, true, bit);
}

size_t kalg_bitset_count(const struct kalg_bitset *bitset)
{
    size_t words;
    size_t count = 0U;

    if (bitset == NULL)
        return 0U;
    words = bitset_word_count(bitset->bit_count);
    for (size_t i = 0U; i < words; i++)
        count += bitset_popcount64(bitset->words[i]);
    return count;
}

void kalg_bitset_clear_all(struct kalg_bitset *bitset)
{
    if (bitset == NULL || bitset->words == NULL)
        return;
    kalg_memset(bitset->words, 0,
                bitset_word_count(bitset->bit_count) * sizeof(uint64_t));
}

size_t kalg_bitset_bit_count(const struct kalg_bitset *bitset)
{
    return bitset != NULL ? bitset->bit_count : 0U;
}
