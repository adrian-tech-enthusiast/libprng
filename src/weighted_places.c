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
 * @file weighted_places.c
 * @brief Draw places of an array of weights, none of them twice, each one with a chance by its
 *   weight.
 *
 * It does what weighted_sample.c does with a pool of all places in their order, without the pool:
 * the places that were drawn say how that pool would look.
 */

#include <stddef.h>
#include "../include/prng.h"
#include "array.h"
#include "generator.h"
#include "weighted_sample.h"

/**
 * Add the weights that are left, in the order of the pool.
 *
 * @param const double *weights
 *   The weights.
 * @param size_t weight_count
 *   How many there are.
 * @param const size_t *places
 *   The place of each step so far in the pool.
 * @param size_t step
 *   The number of steps so far.
 *
 * @return double
 *   The sum.
 */
static double sum_rest(const double *weights, size_t weight_count, const size_t *places, size_t step) {
  double sum = 0.0;
  for (size_t place = step; place < weight_count; place++) {
    size_t entry = prng_internal_find_entry(places, step, place);
    sum += weights[entry];
  }
  return sum;
}

/**
 * Find the first place of the pool where the sum of the weights so far is above a target.
 *
 * @param const double *weights
 *   The weights.
 * @param size_t weight_count
 *   How many there are.
 * @param const size_t *places
 *   The place of each step so far in the pool.
 * @param size_t step
 *   The number of steps so far.
 * @param double target
 *   The target: a number from 0 to 1 times the sum of the weights that are left.
 *
 * @return size_t
 *   The place. When rounding leaves none, it is the last one with a weight above 0.
 */
static size_t find_place(const double *weights, size_t weight_count, const size_t *places, size_t step, double target) {
  double sum_so_far = 0.0;
  size_t last_drawable = step;
  for (size_t place = step; place < weight_count; place++) {
    size_t entry = prng_internal_find_entry(places, step, place);
    double weight = weights[entry];
    sum_so_far += weight;
    if (sum_so_far > target) {
      return place;
    }
    if (weight > 0.0) {
      last_drawable = place;
    }
  }
  return last_drawable;
}

/** {@inheritdoc} */
enum prng_status prng_sample_weighted_places(struct prng *prng, const double *weights, size_t weight_count, size_t *places_out, size_t sample_size) {
  if (!prng_internal_is_started(prng) || weights == NULL || places_out == NULL) {
    return PRNG_BAD_ARGUMENT;
  }
  enum prng_status status = prng_internal_check_weights(weights, weight_count, sample_size);
  if (status != PRNG_OK) {
    return status;
  }
  for (size_t i = 0; i < sample_size; i++) {
    double sum = sum_rest(weights, weight_count, places_out, i);
    double uniform = prng_next_double(prng);
    places_out[i] = find_place(weights, weight_count, places_out, i, uniform * sum);
  }
  for (size_t i = sample_size; i > 0; i--) {
    places_out[i - 1] = prng_internal_find_entry(places_out, i - 1, places_out[i - 1]);
  }
  return PRNG_OK;
}
