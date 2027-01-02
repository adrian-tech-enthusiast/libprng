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
 * @file prng_status_codes.h
 * @brief Everything that a call of this library can answer, and a sentence for each answer.
 */

#ifndef PRNG_STATUS_CODES_H
#define PRNG_STATUS_CODES_H

/**
 * How a call ended. After a refusal, nothing has changed, not even the generator. Only after
 * PRNG_CALLBACK_FAILED, the values before the wrong number are new.
 */
enum prng_status {

  /**
   * It worked.
   */
  PRNG_OK = 0,

  /**
   * The call is wrong: a pointer is NULL, nobody started the generator, an entry has the size 0, an
   * entry of a pool isn't an index into the weights, a weight is negative, or a maximum isn't above
   * its minimum.
   */
  PRNG_BAD_ARGUMENT = 1,

  /**
   * A weight or a limit is NaN or infinite.
   */
  PRNG_NOT_FINITE = 2,

  /**
   * An array is larger than any memory, such as one whose count went below 0; the sum of the
   * weights is above DBL_MAX / 2; or two limits have an infinite distance.
   */
  PRNG_TOO_LARGE = 3,

  /**
   * The sample is larger than the pool, or than the number of entries with a weight above 0.
   */
  PRNG_TOO_FEW_ENTRIES = 4,

  /**
   * The generator of the program gave a number that isn't in [0, 1).
   */
  PRNG_CALLBACK_FAILED = 5,
};

/**
 * Give the sentence for a status, for a message of the program.
 *
 * @param enum prng_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that
 *   is no status has a sentence too, so the answer is never NULL.
 */
const char* prng_status_text(enum prng_status status);

#endif // PRNG_STATUS_CODES_H
