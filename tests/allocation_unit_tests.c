/**
 * @file allocation_unit_tests.c
 * @brief The unit tests of what happens when the memory is missing.
 */

#include <stddef.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/prng.h"
#include "allocation_unit_tests.h"
#include "entries.h"
#include "test_memory.h"

/**
 * The most rounds of the job below, which is more than its requests.
 */
#define MOST_ROUNDS 10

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
  int status = prng_sample(prng, entries, ENTRY_COUNT, 5);
  status += prng_shuffle(prng, entries, ENTRY_COUNT, sizeof(*entries));
  status += prng_seed(prng, 2);
  prng_destroy(prng);
  return (status == 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  struct allocator_counter *counter = test_memory_counter();
  const struct allocator_counter_report report = allocator_counter_fail_each(counter, use_generator, NULL, MOST_ROUNDS);
  int failures = unit_test_report("a generator and its work", report.failed_count == 1, "they ask for memory once");
  failures += unit_test_report("prng_create()", report.wrong_count == 0, "it gives NULL without memory, and no block is left");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
