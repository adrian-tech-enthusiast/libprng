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
 * @brief What the other files ask about a generator.
 */

#ifndef GENERATOR_H
#define GENERATOR_H

#include <stdbool.h>
#include "../include/prng.h"

/**
 * Tell whether a generator can give numbers.
 *
 * No generator that was started has a state of four zeros: its words are SplitMix64's outputs for
 * four different numbers, and only one number is mixed into 0. No step leads to that state either.
 *
 * @param const struct prng *prng
 *   The generator, or NULL.
 *
 * @return bool
 *   true when somebody started it.
 */
bool prng_internal_is_started(const struct prng *prng);

#endif // GENERATOR_H
