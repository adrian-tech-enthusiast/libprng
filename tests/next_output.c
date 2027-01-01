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
 * @file next_output.c
 * @brief A generator whose next output the test chooses.
 */

#include <stdint.h>
#include <num_bits.h>
#include "../include/prng.h"
#include "next_output.h"

/**
 * What undoes a multiplication by 5, and one by 9: 5 * INVERSE_OF_5 is 1 modulo 2^64.
 */
#define INVERSE_OF_5 UINT64_C(0xCCCCCCCCCCCCCCCD)
#define INVERSE_OF_9 UINT64_C(0x8E38E38E38E38E39)

/** {@inheritdoc} */
void set_next_output(struct prng *prng, uint64_t output) {
  uint64_t rotated = output * INVERSE_OF_9;

  // A turn to the right by 7 bits is one to the left by the other 57.
  uint64_t product = num_rotate_left64(rotated, 57);
  prng->state[0] = 1;
  prng->state[1] = product * INVERSE_OF_5;
  prng->state[2] = 2;
  prng->state[3] = 3;
}
