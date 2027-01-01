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
 * @file weighted_sample.h
 * @brief What the two samples by weight share.
 */

#ifndef WEIGHTED_SAMPLE_H
#define WEIGHTED_SAMPLE_H

#include <stddef.h>
#include "../include/prng.h"

/**
 * Tell whether a sample can be drawn from all weights of an array.
 *
 * @param const double *weights
 *   The weights.
 * @param size_t weight_count
 *   How many there are.
 * @param size_t sample_size
 *   The size of the sample.
 *
 * @return enum prng_status
 *   PRNG_OK, or what prng_sample_weighted_places() refuses.
 */
enum prng_status prng_internal_check_weights(const double *weights, size_t weight_count, size_t sample_size);

#endif // WEIGHTED_SAMPLE_H
