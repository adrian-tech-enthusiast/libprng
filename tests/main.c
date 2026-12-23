#include <stdlib.h>
#include "prng_unit_tests.h"
#include "sample_unit_tests.h"

/**
 * Main Unit Testing controller function.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  if (run_prng_unit_tests() != EXIT_SUCCESS) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_sample_unit_tests() != EXIT_SUCCESS) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  // Unit tests succeeded.
  return EXIT_SUCCESS;
}
