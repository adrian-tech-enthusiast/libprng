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
 * @file generator.h
 * @brief What a generator holds.
 *
 * Only the library's own files use it, and the tests that need a certain output: they
 * write the state that gives it.
 */

#ifndef GENERATOR_H
#define GENERATOR_H

#include <stdint.h>
#include "../include/prng.h"

/**
 * The number of words in the state of xoshiro256**.
 */
#define STATE_WORDS 4

/**
 * A generator between two numbers.
 */
struct prng {

  /**
   * The state, which is s in figure 4 of the paper. It is never four zeros.
   *
   * @var uint64_t state[STATE_WORDS].
   */
  uint64_t state[STATE_WORDS];
};

#endif // GENERATOR_H
