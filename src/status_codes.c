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
 * @file status_codes.c
 * @brief The sentence for each status.
 */

#include "../include/prng_status_codes.h"

/** {@inheritdoc} */
const char* prng_status_text(enum prng_status status) {
  switch (status) {
    case PRNG_OK:
      return "It worked.";
    case PRNG_BAD_ARGUMENT:
      return "The call is wrong: a pointer is NULL, nobody started the generator, an entry has the size 0 or isn't an index into the weights, a weight is negative, or a maximum isn't above its minimum.";
    case PRNG_NOT_FINITE:
      return "A weight or a limit is NaN or infinite.";
    case PRNG_TOO_LARGE:
      return "An array is larger than any memory, such as one whose count went below 0, the sum of the weights is above DBL_MAX / 2, or the distance of two limits is infinite.";
    case PRNG_TOO_FEW_ENTRIES:
      return "The sample is larger than the pool, or than the number of entries with a weight above 0.";
    case PRNG_CALLBACK_FAILED:
      return "The generator of the program gave a number that isn't 0 or more and less than 1.";
    default:
      return "This number is no status of libprng.";
  }
}
