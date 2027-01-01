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
#include "../include/prng.h"
#include "array.h"
#include "generator.h"

/** {@inheritdoc} */
enum prng_status prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size) {
  if (!prng_internal_is_started(prng) || items == NULL || item_size == 0) {
    return PRNG_BAD_ARGUMENT;
  }
  if (!prng_internal_array_is_possible(count, item_size)) {
    return PRNG_TOO_LARGE;
  }

  // A shuffle is a sample of all entries.
  prng_internal_draw_items(prng, items, count, item_size, count);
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
