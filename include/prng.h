/**
 * @file prng.h
 * @brief The library's random numbers: xoshiro256** with SplitMix64 seeding.
 *
 * xoshiro256** (Blackman and Vigna), as figure 4 of the paper and the authors'
 * reference code have it: its output step reads s[1], not s[0]. The state is
 * filled with the first four outputs of SplitMix64 (Vigna) started from the seed,
 * as section 5.3 of the paper suggests. prng_child_seed derives the seeds of
 * parallel streams from one seed, so streams need no shared state.
 *
 * @see https://doi.org/10.1145/3460772
 *   David Blackman and Sebastiano Vigna, "Scrambled Linear Pseudorandom Number
 *   Generators", 2021. Also at https://arxiv.org/abs/1805.01407
 * @see https://prng.di.unimi.it/xoshiro256starstar.c
 *   The xoshiro256** reference code, David Blackman and Sebastiano Vigna,
 *   2018.
 * @see https://prng.di.unimi.it/splitmix.c
 *   The SplitMix64 reference code, Sebastiano Vigna, 2015.
 * @see https://doi.org/10.1145/3230636
 *   Daniel Lemire, "Fast Random Integer Generation in an Interval", 2019. Also at
 *   https://arxiv.org/abs/1805.10941
 * @see https://doi.org/10.1145/364520.364540
 *   Richard Durstenfeld, "Algorithm 235: Random permutation", 1964.
 * @see https://doi.org/10.2307/2346567
 *   R. L. Plackett, "The Analysis of Permutations", 1975.
 */

#ifndef PRNG_H
#define PRNG_H

#include <stddef.h>
#include <stdint.h>

/**
 * The number of 64-bit words in the generator's state.
 */
#define PRNG_STATE_WORDS 4

/**
 * The xoshiro256** generator: its state, four 64-bit words, as the authors'
 * reference code's s[].
 */
struct prng {
  /**
   * The generator's state: four 64-bit words, as the reference code's s[].
   *
   * @var uint64_t state[PRNG_STATE_WORDS].
   */
  uint64_t state[PRNG_STATE_WORDS];
};

/**
 * Create a generator seeded with a 64-bit seed.
 *
 * The state is filled with the first four outputs of SplitMix64 started from
 * the seed, through the same function that gives a stream's seed.
 *
 * @param uint64_t seed
 *   The seed; any value works.
 *
 * @return struct prng*
 *   The new generator, which prng_destroy() frees. NULL when the memory is
 *   missing.
 */
struct prng *prng_create(uint64_t seed);

/**
 * Free a generator.
 *
 * @param struct prng *prng
 *   The generator to free; NULL does nothing.
 */
void prng_destroy(struct prng *prng);

/**
 * Reseed an existing generator: refill its state in place.
 *
 * The state is filled with the first four outputs of SplitMix64 started from
 * the seed, as prng_create does. A program that reuses one generator for
 * several streams reseeds it with this function, so reseeding allocates
 * nothing.
 *
 * @param struct prng *prng
 *   The generator to reseed; NULL does nothing.
 * @param uint64_t seed
 *   The seed; any value works.
 */
void prng_seed(struct prng *prng, uint64_t seed);

/**
 * The generator's next output: one step of xoshiro256**.
 *
 * The step is the authors' reference code's, and figure 4 of their paper has it
 * too; the output reads s[1], not s[0].
 *
 * @param struct prng *prng
 *   The generator; NULL gives 0.
 *
 * @return uint64_t
 *   The next 64-bit output; 0 for a NULL generator.
 */
uint64_t prng_next(struct prng *prng);

/**
 * The generator's next double in [0, 1).
 *
 * Formula: (next >> 11) * 0x1.0p-53, the top 53 bits of the output scaled by
 * 2^-53. The shift leaves 53 bits, so the conversion to double is exact. The
 * formula is Vigna's, from https://prng.di.unimi.it/
 *
 * @param struct prng *prng
 *   The generator; NULL gives 0.
 *
 * @return double
 *   The next double in [0, 1); 0 for a NULL generator.
 */
double prng_next_double(struct prng *prng);

/**
 * The generator's next integer in [0, n), by rejection.
 *
 * A modulo of the raw output would be biased, because 2^64 is not a multiple
 * of n, so draws below a threshold are rejected first: the accepted range
 * holds a multiple of n values, so every residue appears equally often. It is
 * algorithm 3 in section 3.1 of Lemire's paper, the one of OpenBSD. An
 * empty range (n == 0) or a one-value range (n == 1) gives 0 without
 * consuming a draw.
 *
 * @param struct prng *prng
 *   The generator; NULL gives 0.
 * @param uint64_t n
 *   The size of the range [0, n).
 *
 * @return uint64_t
 *   A uniform integer in [0, n); 0 for a NULL generator or n <= 1.
 */
uint64_t prng_next_below(struct prng *prng, uint64_t n);

/**
 * Draw several different entries from a pool, by a partial Fisher-Yates shuffle:
 * Durstenfeld's algorithm 235, but from the first entry on.
 *
 * Afterwards the first sample_size entries of the pool are the sample, in the
 * order in which they were drawn, and the rest of the pool is behind them. Every
 * ordered sample is equally likely. A sample as large as the pool is a full
 * shuffle.
 *
 * For each i from 0, the entry i changes places with the entry
 * i + prng_next_below(prng, pool_size - i). So a sample uses exactly sample_size
 * calls of prng_next_below(), and the same seed always gives the same sample.
 *
 * @param struct prng *prng
 *   The generator.
 * @param size_t *pool
 *   The entries to draw from. The caller fills it, with any numbers.
 * @param size_t pool_size
 *   The number of entries in the pool.
 * @param size_t sample_size
 *   The number of entries to draw, at most pool_size.
 *
 * @return int
 *   0 on success; 1 for a NULL generator or pool, or a sample larger than the
 *   pool. Nothing changes then.
 */
int prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size);

/**
 * Draw several different entries from a pool, each with a chance by its weight.
 *
 * It is prng_sample() for entries that aren't equally likely. The pool holds indexes
 * into the weights. Afterwards its first sample_size entries are the sample, in the
 * order in which they were drawn, and the rest of the pool is behind them. An entry
 * is drawn with the chance weight / sum, where the sum is that of the entries that
 * aren't drawn yet: the Plackett-Luce model. Only the ratio of two weights counts,
 * and an entry with the weight 0 is never drawn.
 *
 * For each i from 0, the weights of the entries i to pool_size - 1 are added in the
 * order of the pool, and one prng_next_double() times that sum is the target. The
 * weights are added again in the same order, and the first entry where the sum so far
 * is greater than the target changes places with the entry i. When rounding leaves
 * none, it is the last entry with a weight above 0. So a sample uses exactly
 * sample_size calls of prng_next_double(), the same seed always gives the same
 * sample, and each entry of the sample costs two walks through the rest of the pool.
 *
 * To change the weights between two draws, draw one entry with each call, and give
 * pool + 1 and pool_size - 1 for the next one. With the same weights, that gives the
 * same entries as one call for all of them.
 *
 * @see https://doi.org/10.2307/2346567
 *   R. L. Plackett, "The Analysis of Permutations", 1975.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const double *weights
 *   The weights: 0 or more, and finite. Their sum has to be finite too.
 * @param size_t *pool
 *   The entries to draw from. The caller fills it with indexes into the weights.
 * @param size_t pool_size
 *   The number of entries in the pool.
 * @param size_t sample_size
 *   The number of entries to draw, at most as many as have a weight above 0.
 *
 * @return int
 *   0 on success. 1 for a NULL argument, a sample that is too large, and an entry
 *   whose weight is negative, infinite or not a number, or when the sum of the weights
 *   is too large for a double. Nothing changes then, not even the generator.
 */
int prng_sample_weighted(struct prng *prng, const double *weights, size_t *pool, size_t pool_size, size_t sample_size);

/**
 * Shuffle an array of any type in place: the Fisher-Yates shuffle, Algorithm P
 * in section 3.4.2 of volume 2 of Knuth's The Art of Computer Programming.
 *
 * For i from count down to 2, prng_next_below(prng, i) picks one of the first
 * i entries, and it changes places with entry i - 1. So a shuffle of count
 * entries makes exactly count - 1 calls of prng_next_below(), with count,
 * count - 1, ..., 2, and an array with 0 or 1 entries takes nothing from the
 * generator. Every order is equally likely, and the same seed always gives
 * the same order. For more than 57 entries, not every order can come up,
 * because there are more orders than states of the generator. Two entries
 * change places in blocks of 32 bytes, so no memory is allocated.
 *
 * @param struct prng *prng
 *   The generator.
 * @param void *items
 *   The array to shuffle: count entries of item_size bytes each, in
 *   count * item_size contiguous bytes.
 * @param size_t count
 *   The number of entries in the array.
 * @param size_t item_size
 *   The size of one entry, in bytes.
 *
 * @return int
 *   0 on success; 1 for a NULL generator or array, or an item_size of 0.
 *   Nothing changes then, not even the generator.
 */
int prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size);

/**
 * A stream's seed: SplitMix64's output step.
 *
 * Formula: mix(seed + (index + 1) * 0x9E3779B97F4A7C15), SplitMix64's output
 * number index from seed, counting from 0. Any thread can compute it, so
 * parallel streams are seeded from one seed without sharing state.
 *
 * @param uint64_t seed
 *   The stream's seed; stream i of a seed s is child i of s.
 * @param uint64_t index
 *   The stream's index, counting from 0.
 *
 * @return uint64_t
 *   The seed for that stream.
 */
uint64_t prng_child_seed(uint64_t seed, uint64_t index);

#endif // PRNG_H
