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
 * @file array.h
 * @brief What the samples and the shuffle share: whether an array can exist, and how two
 *   entries of a pool change places.
 */

#ifndef ARRAY_H
#define ARRAY_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/prng.h"

/**
 * Tell whether an array of this size can exist. A count that a failed call gave, such as
 * (size_t)-1, is refused by this.
 *
 * @param size_t count
 *   The number of its entries.
 * @param size_t item_size
 *   The size of an entry in bytes, at least 1.
 *
 * @return bool
 *   true when it can; otherwise false: no array has more than PTRDIFF_MAX bytes, because two
 *   pointers into it couldn't be subtracted then.
 */
bool prng_internal_array_is_possible(size_t count, size_t item_size);

/**
 * Draw some entries of an array, each one of those that are left with the same chance, and put them
 * in front in the order in which they were drawn. The others stay behind them. It is the loop of
 * prng_sample() and of prng_shuffle(), which draws all of them.
 *
 * @param struct prng *prng
 *   The generator, which somebody has started.
 * @param void *items
 *   The array.
 * @param size_t count
 *   The number of its entries.
 * @param size_t item_size
 *   The size of an entry in bytes, at least 1.
 * @param size_t draw_count
 *   How many entries are drawn, at most the count.
 */
void prng_internal_draw_items(struct prng *prng, void *items, size_t count, size_t item_size, size_t draw_count);

/**
 * Let two entries of a pool change places, in a sample by weight.
 *
 * @param size_t *pool
 *   The pool.
 * @param size_t first
 *   The position of one entry.
 * @param size_t second
 *   The position of the other one; may be the same.
 */
void prng_internal_exchange_entries(size_t *pool, size_t first, size_t second);

/**
 * Find the entry at a place of a pool after some steps of a sample, without the pool.
 *
 * Step i lets the entry i change places with the one at places[i], and the pool was 0, 1, 2 and so
 * on before.
 *
 * @param const size_t *places
 *   The place of each step, which is never before the step's own.
 * @param size_t step_count
 *   The number of steps so far.
 * @param size_t place
 *   The place, which isn't in the sample yet: at least step_count.
 *
 * @return size_t
 *   The entry.
 */
size_t prng_internal_find_entry(const size_t *places, size_t step_count, size_t place);

#endif // ARRAY_H
