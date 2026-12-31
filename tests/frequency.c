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
 * @file frequency.c
 * @brief How often things come up, held against their chances.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "frequency.h"

/**
 * How many standard deviations a count may be away from the expected one.
 */
#define MOST_DEVIATIONS 5.0

/**
 * Tell whether a thing came up about as often as its chance says.
 *
 * @param long count
 *   How often it came up.
 * @param double chance
 *   Its chance.
 * @param long trial_count
 *   How often it could come up.
 *
 * @return bool
 *   true when it did.
 */
static bool is_likely(long count, double chance, long trial_count) {
  double expected = (double)trial_count * chance;
  double variance = expected * (1.0 - chance);
  double distance = (double)count - expected;

  // The squares are compared, so no root is needed.
  double largest_square = MOST_DEVIATIONS * MOST_DEVIATIONS * variance;
  return distance * distance <= largest_square;
}

/** {@inheritdoc} */
size_t count_unlikely(const long *counts, const double *chances, size_t count, long trial_count) {
  size_t unlikely_count = 0;
  for (size_t i = 0; i < count; i++) {
    if (!is_likely(counts[i], chances[i], trial_count)) {
      printf("Number %zu came up %ld times in %ld, with a chance of %g.\n", i, counts[i], trial_count, chances[i]);
      unlikely_count++;
    }
  }
  return unlikely_count;
}
