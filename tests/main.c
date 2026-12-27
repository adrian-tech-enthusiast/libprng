/**
 * @file main.c
 * @brief The unit tests of libprng.
 */

#include <stddef.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "draw_unit_tests.h"
#include "generator_unit_tests.h"
#include "refusal_unit_tests.h"
#include "sample_unit_tests.h"
#include "shuffle_unit_tests.h"
#include "weighted_sample_unit_tests.h"

/**
 * Run every group. A group that leaves a block of memory fails.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  if (allocator_counter_install(counter) != 0) {
    // The program ends with a failure anyway.
    (void)unit_test_report("the counter", 0, "it stands before malloc()");
    return EXIT_FAILURE;
  }
  static const struct unit_test_group groups[] = {
    {"the seeds and the outputs", run_generator_unit_tests},
    {"the draws of one number", run_draw_unit_tests},
    {"the samples", run_sample_unit_tests},
    {"the samples by weight", run_weighted_sample_unit_tests},
    {"the shuffles", run_shuffle_unit_tests},
    {"the refusals", run_refusal_unit_tests},
    {"missing memory", run_allocation_unit_tests},
  };
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  return unit_test_run_groups(groups, group_count, allocator_counter_blocks_of_context, counter);
}
