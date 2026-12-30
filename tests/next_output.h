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
 * @file next_output.h
 * @brief A generator whose next output the test chooses.
 */

#ifndef NEXT_OUTPUT_H
#define NEXT_OUTPUT_H

#include <stdint.h>
#include "../src/generator.h"

/**
 * Write a state that gives a certain output next.
 *
 * @param struct prng *prng
 *   The generator.
 * @param uint64_t output
 *   The output.
 */
void set_next_output(struct prng *prng, uint64_t output);

#endif // NEXT_OUTPUT_H
