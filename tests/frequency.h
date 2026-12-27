/**
 * @file frequency.h
 * @brief How often things come up, held against their chances.
 */

#ifndef FREQUENCY_H
#define FREQUENCY_H

#include <stddef.h>

/**
 * Count the things that came up more or less often than their chance allows.
 *
 * A count may be five standard deviations away from the expected one. A right generator
 * leaves this range once in about 1.7 million counts, and the seeds of the tests are fixed.
 * A thing with the chance 0 must not come up at all. Each count that is outside is printed.
 *
 * @param const long *counts
 *   How often each thing came up.
 * @param const double *chances
 *   The chance of each one.
 * @param size_t count
 *   The number of things.
 * @param long trial_count
 *   How often one of them could come up.
 *
 * @return int
 *   The number of things that are outside.
 */
int count_unlikely(const long *counts, const double *chances, size_t count, long trial_count);

#endif // FREQUENCY_H
