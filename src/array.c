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
 * @file array.c
 * @brief Whether an array can exist, and how two entries of a pool change places.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "../include/prng.h"
#include "array.h"

/**
 * The size of the blocks in which two entries of any type change places, in bytes. A block is on
 * the stack, so a shuffle needs no memory, however large an entry is.
 */
#define EXCHANGE_BLOCK_SIZE 32

/**
 * Exchange the bytes of two blocks.
 *
 * @param unsigned char *first
 *   One block.
 * @param unsigned char *second
 *   The other one, which doesn't overlap it.
 * @param size_t size
 *   Their size in bytes, at most EXCHANGE_BLOCK_SIZE.
 */
static void exchange_blocks(unsigned char *first, unsigned char *second, size_t size) {
  unsigned char held[EXCHANGE_BLOCK_SIZE];
  memcpy(held, first, size);
  memcpy(first, second, size);
  memcpy(second, held, size);
}

/**
 * Exchange the bytes of two entries that have the size of a size_t.
 *
 * @param unsigned char *first
 *   One entry.
 * @param unsigned char *second
 *   The other one, which doesn't overlap it.
 */
static void exchange_sizes(unsigned char *first, unsigned char *second) {
  size_t held_first;
  size_t held_second;
  memcpy(&held_first, first, sizeof(held_first));
  memcpy(&held_second, second, sizeof(held_second));
  memcpy(first, &held_second, sizeof(held_second));
  memcpy(second, &held_first, sizeof(held_first));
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
  if (item_size == sizeof(size_t)) {
    // The entries of a pool are the ones that change places most often, and this is much faster.
    exchange_sizes(first, second);
    return;
  }
  size_t offset = 0;
  while (item_size - offset > EXCHANGE_BLOCK_SIZE) {
    exchange_blocks(first + offset, second + offset, EXCHANGE_BLOCK_SIZE);
    offset += EXCHANGE_BLOCK_SIZE;
  }
  exchange_blocks(first + offset, second + offset, item_size - offset);
}

/** {@inheritdoc} */
bool prng_internal_array_is_possible(size_t count, size_t item_size) {
  size_t largest_count = PTRDIFF_MAX / item_size;
  return count <= largest_count;
}

/** {@inheritdoc} */
void prng_internal_draw_items(struct prng *prng, void *items, size_t count, size_t item_size, size_t draw_count) {
  unsigned char *bytes = items;
  for (size_t i = 0; i < draw_count; i++) {
    size_t rest_count = count - i;
    size_t drawn = i + (size_t)prng_next_below(prng, rest_count);

    // memcpy() must not copy an entry onto itself.
    if (drawn != i) {
      exchange_items(bytes + i * item_size, bytes + drawn * item_size, item_size);
    }
  }
}

/** {@inheritdoc} */
void prng_internal_exchange_entries(size_t *pool, size_t first, size_t second) {
  size_t held = pool[first];
  pool[first] = pool[second];
  pool[second] = held;
}

/** {@inheritdoc} */
size_t prng_internal_find_entry(const size_t *places, size_t step_count, size_t place) {
  // A step that drew this place has put the entry there that stood at the step's own place before.
  size_t entry = place;
  for (size_t step = step_count; step > 0; step--) {
    if (places[step - 1] == entry) {
      entry = step - 1;
    }
  }
  return entry;
}
