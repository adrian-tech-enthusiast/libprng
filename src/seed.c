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
 * @file seed.c
 * @brief SplitMix64: make the seed of each stream from one seed.
 *
 * It follows Vigna's code, and prng.h has the link to it.
 */

#include <stdint.h>
#include <num_bits.h>
#include "../include/prng.h"

/** {@inheritdoc} */
uint64_t prng_child_seed(uint64_t seed, uint64_t index) {
  // The state before output number index, without the outputs before it.
  uint64_t state = seed + index * NUM_SPLITMIX64_STEP;
  return num_next_splitmix64(&state);
}
