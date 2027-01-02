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
 * @file fill.c
 * @brief Fill an array with random numbers between two limits.
 */

#include <math.h>
#include <stddef.h>
#include <num_check.h>
#include "../include/prng.h"
#include "array.h"

/**
 * Tell whether an array can be filled with the numbers between two limits.
 *
 * @param double minimum
 *   The lower limit.
 * @param double maximum
 *   The upper limit.
 * @param size_t count
 *   How many numbers the array takes.
 *
 * @return enum prng_status
 *   PRNG_OK, or what is wrong with the limits or the count.
 */
static enum prng_status check_request(double minimum, double maximum, size_t count) {
  if (!prng_internal_array_is_possible(count, sizeof(double))) {
    return PRNG_TOO_LARGE;
  }
  if (!isfinite(minimum) || !isfinite(maximum)) {
    return PRNG_NOT_FINITE;
  }
  if (maximum <= minimum) {
    return PRNG_BAD_ARGUMENT;
  }
  double distance = maximum - minimum;
  return isfinite(distance) ? PRNG_OK : PRNG_TOO_LARGE;
}

/**
 * Give the number between two limits that belongs to a random number.
 *
 * @param double number
 *   The random number, 0 or more and less than 1.
 * @param double minimum
 *   The lower limit.
 * @param double maximum
 *   The upper limit.
 *
 * @return double
 *   The number. It is always below the upper limit: when the sum is rounded up to it, it is the
 *   next number below.
 */
static double find_between(double number, double minimum, double maximum) {
  double between = minimum + (number * (maximum - minimum));
  return (between < maximum) ? between : nextafter(maximum, minimum);
}

/** {@inheritdoc} */
enum prng_status prng_fill_between(prng_uniform_function uniform, void *context, double minimum, double maximum, double *values_out, size_t count) {
  if (uniform == NULL || values_out == NULL) {
    return PRNG_BAD_ARGUMENT;
  }
  enum prng_status status = check_request(minimum, maximum, count);
  if (status != PRNG_OK) {
    return status;
  }
  for (size_t i = 0; i < count; i++) {
    double number = uniform(context);
    if (!num_is_probability_below_one(number)) {
      return PRNG_CALLBACK_FAILED;
    }
    values_out[i] = find_between(number, minimum, maximum);
  }
  return PRNG_OK;
}
