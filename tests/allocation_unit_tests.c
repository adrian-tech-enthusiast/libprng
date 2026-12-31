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
 * @file allocation_unit_tests.c
 * @brief The unit tests of what happens when the memory is missing.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/prng.h"
#include "allocation_unit_tests.h"
#include "entries.h"

/**
 * The number of entries that the job below shuffles.
 */
#define ENTRY_COUNT 20

/**
 * Create a generator, use it, and start it anew.
 *
 * @param void *context
 *   Nothing.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result use_generator(void *context) {
  (void)context;
  struct prng *prng = prng_create(1);
  if (prng == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  size_t entries[ENTRY_COUNT];
  fill_entries(entries, ENTRY_COUNT);
  enum prng_status sample_status = prng_sample(prng, entries, ENTRY_COUNT, 5);
  enum prng_status shuffle_status = prng_shuffle(prng, entries, ENTRY_COUNT, sizeof(*entries));
  enum prng_status seed_status = prng_seed(prng, 2);
  prng_destroy(prng);
  bool is_right = (sample_status == PRNG_OK && shuffle_status == PRNG_OK && seed_status == PRNG_OK);
  return is_right ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job counted_job = {.run = use_generator, .request_count = 1};
  char text[ALLOCATOR_COUNTER_TEXT_SIZE];
  int answer = allocator_counter_fail_both_ways(counter, &counted_job, text, sizeof(text));
  bool is_right = (answer != 0);
  int failures = unit_test_report("a generator and its work", is_right, text);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
