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
 * @brief Draw entries of a pool, none of them twice, each one with a chance by its weight.
 */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include "../include/prng.h"
#include "array.h"
#include "generator.h"
#include "weighted_sample.h"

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
 * Add the weights of a pool, in the order of its entries.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool.
 *
 * @return double
 *   The sum.
 */
static double weighted_pool_sum(const struct prng_weighted_pool *pool) {
  double sum = 0.0;
  for (size_t i = 0; i < pool->entry_count; i++) {
    sum += pool->weights[pool->entries[i]];
  }
  return sum;
}

/**
 * Find the first entry where the sum of the weights so far is above a target.
 *
 * @param const struct prng_weighted_pool *pool
 *   The pool, with at least one weight above 0.
 * @param double target
 *   The target, from 0 to the sum of all weights.
 *
 * @return size_t
 *   The position of the entry in the pool.
 */
static size_t weighted_pool_find(const struct prng_weighted_pool *pool, double target) {
  double sum_so_far = 0.0;
  size_t last_drawable = 0;
  for (size_t i = 0; i < pool->entry_count; i++) {
    double weight = pool->weights[pool->entries[i]];
    sum_so_far += weight;
    if (sum_so_far > target) {
      return i;
    }
    if (weight > 0.0) {
      last_drawable = i;
    }
  }

  // The target is the sum itself for the smallest numbers of all: 0.6 times the smallest
  // double is that double again.
  return last_drawable;
}

/**
 * Draw an entry by its weight, and take it out of the pool: it changes places with the
 * first one, and the pool begins behind it then.
 *
 * @param struct prng *prng
 *   The generator.
 * @param struct prng_weighted_pool *pool
 *   The pool, with at least one weight above 0.
 */
static void weighted_pool_draw(struct prng *prng, struct prng_weighted_pool *pool) {
  double sum = weighted_pool_sum(pool);
  double uniform = prng_next_double(prng);
  double target = uniform * sum;
  size_t drawn = weighted_pool_find(pool, target);
  prng_internal_exchange_entries(pool->entries, 0, drawn);
  pool->entries++;
  pool->entry_count--;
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
  struct prng_weighted_pool rest = *pool;
  for (size_t i = 0; i < sample_size; i++) {
    weighted_pool_draw(prng, &rest);
  }
  return PRNG_OK;
}

/** {@inheritdoc} */
enum prng_status prng_internal_check_weights(const double *weights, size_t weight_count, size_t sample_size) {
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
