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

  // Each step draws one of the entries that are left, and puts it behind the sample.
  for (size_t i = 0; i < sample_size; i++) {
    size_t rest_count = pool_size - i;
    size_t drawn = i + (size_t)prng_next_below(prng, rest_count);
    prng_internal_exchange_entries(pool, i, drawn);
  }
  return PRNG_OK;
}
