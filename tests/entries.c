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
 * @file entries.c
 * @brief Arrays of entries that a test can recognize again.
 */

#include <stddef.h>
#include "entries.h"

/** {@inheritdoc} */
void fill_entries(size_t *entries_out, size_t count) {
  for (size_t i = 0; i < count; i++) {
    entries_out[i] = i;
  }
}
