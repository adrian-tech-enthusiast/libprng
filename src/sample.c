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
 * @file sample.c
 * @brief Draw entries of a pool, none of them twice, each one with the same chance.
 *
 * It is the shuffle of Durstenfeld, from the first entry on, which stops when the sample is
 * full.
 */

#include <stddef.h>
#include "../include/prng.h"
#include "array.h"
#include "generator.h"

/** {@inheritdoc} */
enum prng_status prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size) {
  if (!prng_internal_is_started(prng) || pool == NULL) {
    return PRNG_BAD_ARGUMENT;
  }
  if (!prng_internal_array_is_possible(pool_size, sizeof(*pool))) {
    return PRNG_TOO_LARGE;
  }
  if (sample_size > pool_size) {
    return PRNG_TOO_FEW_ENTRIES;
  }

  prng_internal_draw_items(prng, pool, pool_size, sizeof(*pool), sample_size);
  return PRNG_OK;
}

/**
 * Draw places of an array, none of them twice: the steps of prng_sample() without its pool.
 *
 * @param struct prng *prng
 *   The generator, which somebody started.
 * @param size_t place_count
 *   The number of places to draw from.
 * @param size_t *places_out
 *   Receives the sample, in the order in which it was drawn.
 * @param size_t sample_size
 *   The number of places to draw, at most place_count.
 */
static void draw_places(struct prng *prng, size_t place_count, size_t *places_out, size_t sample_size) {
  // First, where each step of prng_sample() would find its entry in the pool.
  for (size_t i = 0; i < sample_size; i++) {
    size_t rest_count = place_count - i;
    places_out[i] = i + (size_t)prng_next_below(prng, rest_count);
  }

  // Then the entry itself, from the last step back: each one needs the places of the steps before.
  for (size_t i = sample_size; i > 0; i--) {
    places_out[i - 1] = prng_internal_find_entry(places_out, i - 1, places_out[i - 1]);
  }
}

/** {@inheritdoc} */
enum prng_status prng_sample_places(struct prng *prng, size_t place_count, size_t *places_out, size_t sample_size) {
  if (!prng_internal_is_started(prng) || places_out == NULL) {
    return PRNG_BAD_ARGUMENT;
  }

  // The size of an entry isn't known here, and no entry is smaller than a byte.
  if (!prng_internal_array_is_possible(place_count, 1)) {
    return PRNG_TOO_LARGE;
  }
  if (sample_size > place_count) {
    return PRNG_TOO_FEW_ENTRIES;
  }

  draw_places(prng, place_count, places_out, sample_size);
  return PRNG_OK;
}
