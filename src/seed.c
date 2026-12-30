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
#include <num.h>
#include "../include/prng.h"

/**
 * What SplitMix64 adds to its state at each step: 2^64 divided by the golden ratio, as an
 * odd number.
 */
static const uint64_t splitmix64_golden = UINT64_C(0x9E3779B97F4A7C15);

/** {@inheritdoc} */
uint64_t prng_child_seed(uint64_t seed, uint64_t index) {
  uint64_t step_count = index + 1;
  uint64_t added = step_count * splitmix64_golden;
  uint64_t state = seed + added;
  return num_mix64(state);
}
