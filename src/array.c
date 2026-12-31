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
#include "array.h"

/** {@inheritdoc} */
bool prng_internal_array_is_possible(size_t count, size_t item_size) {
  size_t largest_count = PTRDIFF_MAX / item_size;
  return count <= largest_count;
}

/** {@inheritdoc} */
void prng_internal_exchange_entries(size_t *pool, size_t first, size_t second) {
  size_t held = pool[first];
  pool[first] = pool[second];
  pool[second] = held;
}
