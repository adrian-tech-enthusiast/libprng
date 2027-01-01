/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file shuffle.c
 * @brief Shuffle an array of any type in place, from its last entry down.
 */

#include <stddef.h>
#include <string.h>
#include "../include/prng.h"
#include "array.h"
#include "generator.h"

/**
 * The size of the blocks in which two entries of a shuffle change places, in bytes. A block
 * is on the stack, so a shuffle needs no memory, however large an entry is.
 */
#define SHUFFLE_BLOCK_SIZE 32

/**
 * Exchange the bytes of two blocks.
 *
 * @param unsigned char *first
 *   One block.
 * @param unsigned char *second
 *   The other one, which doesn't overlap it.
 * @param size_t size
 *   Their size in bytes, at most SHUFFLE_BLOCK_SIZE.
 */
static void exchange_blocks(unsigned char *first, unsigned char *second, size_t size) {
  unsigned char held[SHUFFLE_BLOCK_SIZE];
  memcpy(held, first, size);
  memcpy(first, second, size);
  memcpy(second, held, size);
}

/**
 * Exchange two entries of any type, block by block.
 *
 * @param unsigned char *first
 *   One entry.
 * @param unsigned char *second
 *   The other one, which doesn't overlap it.
 * @param size_t item_size
 *   The size of an entry in bytes.
 */
static void exchange_items(unsigned char *first, unsigned char *second, size_t item_size) {
  size_t offset = 0;
  while (item_size - offset > SHUFFLE_BLOCK_SIZE) {
    exchange_blocks(first + offset, second + offset, SHUFFLE_BLOCK_SIZE);
    offset += SHUFFLE_BLOCK_SIZE;
  }
  exchange_blocks(first + offset, second + offset, item_size - offset);
}

/** {@inheritdoc} */
enum prng_status prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size) {
  if (!prng_internal_is_started(prng) || items == NULL || item_size == 0) {
    return PRNG_BAD_ARGUMENT;
  }
  if (!prng_internal_array_is_possible(count, item_size)) {
    return PRNG_TOO_LARGE;
  }

  // Each step draws the entry for the last place that is still open.
  unsigned char *bytes = items;
  for (size_t open_count = count; open_count > 1; open_count--) {
    size_t drawn = (size_t)prng_next_below(prng, open_count);
    unsigned char *drawn_item = bytes + drawn * item_size;
    unsigned char *last_item = bytes + (open_count - 1) * item_size;

    // memcpy() must not copy an entry onto itself.
    if (drawn_item != last_item) {
      exchange_items(drawn_item, last_item, item_size);
    }
  }
  return PRNG_OK;
}

/** {@inheritdoc} */
enum prng_status prng_shuffle_sizes(struct prng *prng, size_t *values, size_t count) {
  return prng_shuffle(prng, values, count, sizeof(*values));
}

/** {@inheritdoc} */
enum prng_status prng_shuffle_doubles(struct prng *prng, double *values, size_t count) {
  return prng_shuffle(prng, values, count, sizeof(*values));
}
