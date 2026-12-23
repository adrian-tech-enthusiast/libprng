#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/prng.h"
#include "allocation_unit_tests.h"

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  int failures = 0;

  // With enough memory: one call and one block, which goes back.
  const size_t earlier_call_count = allocator_counter_calls(counter);
  struct prng *prng = prng_create(1);
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  const size_t block_count = allocator_counter_blocks(counter);
  prng_destroy(prng);
  const size_t left_count = allocator_counter_blocks(counter);
  if (call_count == 1 && block_count == 1 && left_count == 0) {
    printf("PASS: a generator is one block, and it goes back\n");
  } else {
    printf("FAIL: a generator took %zu calls and %zu blocks, and %zu blocks are left\n", call_count, block_count, left_count);
    failures++;
  }

  // Without memory there is no generator, and destroying nothing does nothing.
  allocator_counter_fail_once(counter, 1);
  prng = prng_create(1);
  allocator_counter_fail_none(counter);
  if (prng == NULL) {
    printf("PASS: prng_create() gives NULL without memory\n");
  } else {
    printf("FAIL: prng_create() gave a generator without memory\n");
    failures++;
  }
  prng_destroy(prng);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
