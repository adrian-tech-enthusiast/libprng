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
 * @file weighted_sample.c
 * @brief Draw entries of a pool, or places of an array, none of them twice, each one with a chance
 *   by its weight.
 */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include "../include/prng.h"
#include "array.h"
#include "generator.h"

/**
 * The most that the weights of a pool may add up to. Each draw adds them in another order,
 * which rounds in another way, and up to this half no order gives an infinite sum.
 */
#define LARGEST_SUM (DBL_MAX / 2)

/**
 * What a check of all weights finds.
 */
struct weight_check {

  /**
   * The sum of the weights so far.
   *
   * @var double sum.
   */
  double sum;

  /**
   * How many of them are above 0.
   *
   * @var size_t drawable_count.
   */
  size_t drawable_count;
};

/**
 * Check a weight, and add it to what is known.
 *
 * @param struct weight_check *check
 *   What is known of the weights before it.
 * @param double weight
 *   The weight.
 *
 * @return enum prng_status
 *   PRNG_OK, or why no sample can use this weight.
 */
static enum prng_status check_weight(struct weight_check *check, double weight) {
  if (!isfinite(weight)) {
    return PRNG_NOT_FINITE;
  }
  if (weight < 0.0) {
    return PRNG_BAD_ARGUMENT;
  }
  check->sum += weight;
  check->drawable_count += (weight > 0.0) ? 1 : 0;
  return PRNG_OK;
}

/**
 * Tell whether the weights that were checked can give a sample.
 *
 * @param const struct weight_check *check
 *   What is known of all weights.
 * @param size_t sample_size
 *   The number of entries to draw.
 *
 * @return enum prng_status
 *   PRNG_OK, or why they can't.
 */
static enum prng_status finish_check(const struct weight_check *check, size_t sample_size) {
  if (check->sum > LARGEST_SUM) {
    return PRNG_TOO_LARGE;
  }
  return (sample_size <= check->drawable_count) ? PRNG_OK : PRNG_TOO_FEW_ENTRIES;
}

/**
 * Tell whether a pool can give a sample.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool.
 * @param size_t sample_size
 *   The number of entries to draw.
 *
 * @return enum prng_status
 *   PRNG_OK, or why it can't.
 */
static enum prng_status check_pool(const struct prng_weighted_pool *pool, size_t sample_size) {
  if (pool->weights == NULL || pool->entries == NULL) {
    return PRNG_BAD_ARGUMENT;
  }
  if (!prng_internal_array_is_possible(pool->weight_count, sizeof(*pool->weights)) || !prng_internal_array_is_possible(pool->entry_count, sizeof(*pool->entries))) {
    return PRNG_TOO_LARGE;
  }
  struct weight_check check = {0};
  for (size_t i = 0; i < pool->entry_count; i++) {
    size_t entry = pool->entries[i];
    enum prng_status status = (entry < pool->weight_count) ? check_weight(&check, pool->weights[entry]) : PRNG_BAD_ARGUMENT;
    if (status != PRNG_OK) {
      return status;
    }
  }
  return finish_check(&check, sample_size);
}

/**
 * What is left after some steps of a sample. It is a pool with an entry at each place, and the
 * places before the step are drawn. A sample of a pool has the entries. A sample of places has
 * none, and the places that were drawn say how the pool would look.
 *
 * The loops over the weights get a copy of it. So the compiler knows that nothing changes it on the
 * way, and a sample of a pool takes about as long as with loops of its own.
 */
struct weighted_rest {

  /**
   * The weight of each entry.
   *
   * @var const double *weights.
   */
  const double *weights;

  /**
   * The entry at each place, or NULL for a sample without a pool.
   *
   * @var const size_t *entries.
   */
  const size_t *entries;

  /**
   * The place that each step so far has drawn. It is read only when there are no entries.
   *
   * @var const size_t *drawn_places.
   */
  const size_t *drawn_places;

  /**
   * How many places there are, with those that are drawn.
   *
   * @var size_t place_count.
   */
  size_t place_count;

  /**
   * How many steps there were.
   *
   * @var size_t step_count.
   */
  size_t step_count;
};

/**
 * Give the weight of the entry at a place.
 *
 * @param struct weighted_rest rest
 *   What is left.
 * @param size_t place
 *   The place, one that isn't drawn.
 *
 * @return double
 *   The weight.
 */
static double read_weight(struct weighted_rest rest, size_t place) {
  if (rest.entries != NULL) {
    return rest.weights[rest.entries[place]];
  }
  size_t entry = prng_internal_find_entry(rest.drawn_places, rest.step_count, place);
  return rest.weights[entry];
}

/**
 * Add the weights that are left, in the order of their places.
 *
 * @param struct weighted_rest rest
 *   What is left.
 *
 * @return double
 *   The sum.
 */
static double sum_weights(struct weighted_rest rest) {
  double sum = 0.0;
  for (size_t place = rest.step_count; place < rest.place_count; place++) {
    sum += read_weight(rest, place);
  }
  return sum;
}

/**
 * Find the first place where the sum of the weights so far is above a target.
 *
 * @param struct weighted_rest rest
 *   What is left, with at least one weight above 0.
 * @param double target
 *   The target, from 0 to the sum of all weights that are left.
 *
 * @return size_t
 *   The place.
 */
static size_t find_place(struct weighted_rest rest, double target) {
  double sum_so_far = 0.0;
  size_t last_drawable = rest.step_count;
  for (size_t place = rest.step_count; place < rest.place_count; place++) {
    double weight = read_weight(rest, place);
    sum_so_far += weight;
    if (sum_so_far > target) {
      return place;
    }
    if (weight > 0.0) {
      last_drawable = place;
    }
  }

  // The target is the sum itself for the smallest numbers of all: 0.6 times the smallest
  // double is that double again.
  return last_drawable;
}

/**
 * Draw the place of the next step by the weights.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const struct weighted_rest *rest
 *   What is left, with at least one weight above 0.
 *
 * @return size_t
 *   The place.
 */
static size_t draw_place(struct prng *prng, const struct weighted_rest *rest) {
  double sum = sum_weights(*rest);
  double uniform = prng_next_double(prng);
  return find_place(*rest, uniform * sum);
}

/** {@inheritdoc} */
enum prng_status prng_sample_weighted(struct prng *prng, const struct prng_weighted_pool *pool, size_t sample_size) {
  if (!prng_internal_is_started(prng) || pool == NULL) {
    return PRNG_BAD_ARGUMENT;
  }
  enum prng_status status = check_pool(pool, sample_size);
  if (status != PRNG_OK) {
    return status;
  }
  struct weighted_rest rest = {.weights = pool->weights, .entries = pool->entries, .place_count = pool->entry_count};
  for (; rest.step_count < sample_size; rest.step_count++) {
    size_t drawn = draw_place(prng, &rest);
    prng_internal_exchange_entries(pool->entries, rest.step_count, drawn);
  }
  return PRNG_OK;
}

/**
 * Tell whether an array of weights can give a sample.
 *
 * @param const double *weights
 *   The weights.
 * @param size_t weight_count
 *   How many there are.
 * @param size_t sample_size
 *   The number of places to draw.
 *
 * @return enum prng_status
 *   PRNG_OK, or why it can't.
 */
static enum prng_status check_weights(const double *weights, size_t weight_count, size_t sample_size) {
  if (!prng_internal_array_is_possible(weight_count, sizeof(*weights))) {
    return PRNG_TOO_LARGE;
  }
  struct weight_check check = {0};
  for (size_t i = 0; i < weight_count; i++) {
    enum prng_status status = check_weight(&check, weights[i]);
    if (status != PRNG_OK) {
      return status;
    }
  }
  return finish_check(&check, sample_size);
}

/** {@inheritdoc} */
enum prng_status prng_sample_weighted_places(struct prng *prng, const double *weights, size_t weight_count, size_t *places_out, size_t sample_size) {
  if (!prng_internal_is_started(prng) || weights == NULL || places_out == NULL) {
    return PRNG_BAD_ARGUMENT;
  }
  enum prng_status status = check_weights(weights, weight_count, sample_size);
  if (status != PRNG_OK) {
    return status;
  }
  struct weighted_rest rest = {.weights = weights, .drawn_places = places_out, .place_count = weight_count};
  for (; rest.step_count < sample_size; rest.step_count++) {
    places_out[rest.step_count] = draw_place(prng, &rest);
  }

  // From the last step to the first one, each place becomes the entry that stood there.
  for (size_t i = sample_size; i > 0; i--) {
    places_out[i - 1] = prng_internal_find_entry(places_out, i - 1, places_out[i - 1]);
  }
  return PRNG_OK;
}
