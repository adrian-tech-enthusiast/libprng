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
 * @file main.c
 * @brief The unit tests of libprng.
 */

#include <stddef.h>
#include <test.h>
#include "draw_unit_tests.h"
#include "fill_unit_tests.h"
#include "generator_unit_tests.h"
#include "places_unit_tests.h"
#include "refusal_unit_tests.h"
#include "sample_unit_tests.h"
#include "shuffle_unit_tests.h"
#include "status_unit_tests.h"
#include "weighted_sample_unit_tests.h"

/**
 * Run every group. A group that leaves an open file fails.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"the seeds and the outputs", run_generator_unit_tests, NULL},
    {"the draws of one number", run_draw_unit_tests, NULL},
    {"an array between two limits", run_fill_unit_tests, NULL},
    {"the samples", run_sample_unit_tests, NULL},
    {"the samples by weight", run_weighted_sample_unit_tests, NULL},
    {"the samples without a pool", run_places_unit_tests, NULL},
    {"the shuffles", run_shuffle_unit_tests, NULL},
    {"the refusals", run_refusal_unit_tests, NULL},
    {"the sentences for the statuses", run_status_unit_tests, NULL},
  };
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
