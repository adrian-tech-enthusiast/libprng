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
 * Let two entries of a pool change places.
 *
 * Only the two samples need it. The items of a shuffle have any size, so shuffle.c exchanges
 * their bytes.
 *
 * @param size_t *pool
 *   The pool.
 * @param size_t first
 *   The position of one entry.
 * @param size_t second
 *   The position of the other one; may be the same.
 */
void prng_internal_exchange_entries(size_t *pool, size_t first, size_t second);

#endif // ARRAY_H
