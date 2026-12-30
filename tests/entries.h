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
 * @file entries.h
 * @brief Arrays of entries that a test can recognize again.
 */

#ifndef ENTRIES_H
#define ENTRIES_H

#include <stddef.h>

/**
 * Fill an array with the numbers from 0 on.
 *
 * @param size_t *entries_out
 *   Receives the numbers.
 * @param size_t count
 *   How many.
 */
void fill_entries(size_t *entries_out, size_t count);

#endif // ENTRIES_H
