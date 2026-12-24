/**
 * @file prng.c
 * @brief The library's random numbers: xoshiro256** with SplitMix64 seeding.
 *
 * The generator follows figure 4 of Blackman and Vigna's paper, with the constants
 * of its tables 2 and 3, and the seeding and the derived seeds follow Vigna's code
 * of SplitMix64; prng.h names both. The output reads s[1], not s[0]: a version
 * written from memory with s[0] gives other numbers.
 */

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include "../include/prng.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(FLT_RADIX == 2 && DBL_MANT_DIG >= 53, "libprng needs a double of at least 53 bits: prng_next_double() puts 53 bits of an output into one");
_Static_assert(SIZE_MAX <= UINT64_MAX, "libprng needs a size_t of at most 64 bits: prng_sample() and prng_shuffle() count in an uint64_t");

/**
 * SplitMix64's additive constant: the odd golden-ratio constant of the
 * authors' reference code.
 */
static const uint64_t splitmix64_golden = UINT64_C(0x9E3779B97F4A7C15);

/**
 * SplitMix64's two mixing multipliers, from the same reference code.
 */
static const uint64_t splitmix64_multiplier_first = UINT64_C(0xBF58476D1CE4E5B9);
static const uint64_t splitmix64_multiplier_second = UINT64_C(0x94D049BB133111EB);

/**
 * Rotate value left by bit_count bits, as the authors' reference code does.
 *
 * Formula: rotl(x, k) = (x << k) | (x >> (64 - k)).
 *
 * @param uint64_t value
 *   The value to rotate.
 * @param unsigned bit_count
 *   The rotation width, in bits; the callers pass 7 and 45.
 *
 * @return uint64_t
 *   The rotated value.
 */
static uint64_t rotate_left(uint64_t value, unsigned bit_count) {
  // The two shifted halves, then their union.
  uint64_t shifted_up = value << bit_count;
  uint64_t shifted_down = value >> (64 - bit_count);
  uint64_t rotated = shifted_up | shifted_down;
  return rotated;
}

/**
 * SplitMix64's mixing steps on a state value: the reference code's three
 * mixings.
 *
 * @param uint64_t state
 *   The state value to mix.
 *
 * @return uint64_t
 *   The mixed value.
 */
static uint64_t splitmix64_mix(uint64_t state) {
  // The three mixings, in the reference code's order.
  uint64_t mixed = state;
  mixed = (mixed ^ (mixed >> 30)) * splitmix64_multiplier_first;
  mixed = (mixed ^ (mixed >> 27)) * splitmix64_multiplier_second;
  uint64_t output = mixed ^ (mixed >> 31);
  return output;
}

/** {@inheritdoc} */
struct prng *prng_create(uint64_t seed) {
  // Allocate the generator's storage.
  struct prng *prng = allocator_allocate(1, sizeof(*prng));
  if (prng == NULL) {
    return NULL;
  }

  // Fill its state from the seed.
  prng_seed(prng, seed);

  return prng;
}

/** {@inheritdoc} */
void prng_destroy(struct prng *prng) {
  // The generator owns no children, and freeing NULL does nothing.
  allocator_free(prng);
}

/** {@inheritdoc} */
void prng_seed(struct prng *prng, uint64_t seed) {
  // A NULL generator has nothing to refill.
  if (prng == NULL) {
    return;
  }

  // Fill the state with the first four SplitMix64 outputs from the seed,
  // through the same function that gives a stream's seed, so the two cannot
  // drift apart.
  for (size_t i = 0; i < PRNG_STATE_WORDS; i++) {
    prng->state[i] = prng_child_seed(seed, i);
  }
}

/** {@inheritdoc} */
uint64_t prng_next(struct prng *prng) {
  // A NULL generator has no state to read.
  if (prng == NULL) {
    return 0;
  }

  // The output, one step of xoshiro256** (figure 4 of the paper, with S = 5, R = 7
  // and T = 9 from its table 3): result = rotl(s[1] * 5, 7) * 9. The output reads
  // s[1], not s[0].
  uint64_t scrambled = prng->state[1] * UINT64_C(5);
  uint64_t rotated = rotate_left(scrambled, 7);
  uint64_t result = rotated * UINT64_C(9);

  // The state update, in the order of figure 4, with A = 17 and B = 45 from table 2.
  // The save keeps s[1] << 17 from before the update, since the update overwrites
  // s[1].
  uint64_t saved_shifted_s1 = prng->state[1] << 17;
  prng->state[2] ^= prng->state[0];
  prng->state[3] ^= prng->state[1];
  prng->state[1] ^= prng->state[2];
  prng->state[0] ^= prng->state[3];
  prng->state[2] ^= saved_shifted_s1;
  prng->state[3] = rotate_left(prng->state[3], 45);

  return result;
}

/** {@inheritdoc} */
double prng_next_double(struct prng *prng) {
  // The next raw output.
  uint64_t next = prng_next(prng);

  // The double in [0, 1): the top 53 bits of the output, scaled by 2^-53.
  // The shift leaves 53 bits, so the conversion to double is exact.
  uint64_t top_bits = next >> 11;
  double scaled = (double)top_bits;
  double uniform = scaled * 0x1.0p-53;
  return uniform;
}

/** {@inheritdoc} */
uint64_t prng_next_below(struct prng *prng, uint64_t n) {
  // A NULL generator has no state to read.
  if (prng == NULL) {
    return 0;
  }

  // An empty range (n == 0) or a one-value range (n == 1) can only give 0,
  // and no draw is consumed for them.
  if (n <= 1) {
    return 0;
  }

  // The rejection (algorithm 3 in section 3.1 of Lemire's paper): 2^64 is not a
  // multiple of n, so the lowest 2^64 mod n values are rejected and the rest are
  // taken modulo n. The threshold is 2^64 mod n, computed without forming 2^64,
  // because (2^64 - n) mod n == 2^64 mod n.
  uint64_t wrapped = UINT64_MAX - n + UINT64_C(1);   // 2^64 - n.
  uint64_t threshold = wrapped % n;                  // 2^64 mod n.

  // Draw until the value is in the unbiased range [threshold, 2^64), which
  // holds a multiple of n values, so every residue appears equally often.
  // The threshold is less than half of 2^64, so more than half of all outputs
  // are taken, and on average the loop ends after fewer than two rounds. Only a
  // state of four zeros would never leave it, and no seed gives that one.
  uint64_t draw;
  do {
    draw = prng_next(prng);
  } while (draw < threshold);

  // The residue, now uniform in [0, n).
  uint64_t result = draw % n;
  return result;
}

/**
 * Let two entries of a pool change places.
 *
 * @param size_t *pool
 *   The pool.
 * @param size_t first
 *   The position of one entry.
 * @param size_t second
 *   The position of the other one; may be the same.
 */
static void exchange_entries(size_t *pool, size_t first, size_t second) {
  size_t held = pool[first];
  pool[first] = pool[second];
  pool[second] = held;
}

/** {@inheritdoc} */
int prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size) {
  if (prng == NULL || pool == NULL || sample_size > pool_size) {
    return 1;
  }

  // Each step takes one of the entries that aren't drawn yet, itself included,
  // and swaps it to the end of the sample.
  for (size_t i = 0; i < sample_size; i++) {
    size_t offset = (size_t)prng_next_below(prng, pool_size - i);
    exchange_entries(pool, i, i + offset);
  }
  return 0;
}

/**
 * Tell whether a sample can be drawn by these weights.
 *
 * @param const double *weights
 *   The weights.
 * @param const size_t *pool
 *   The indexes of the entries to draw from.
 * @param size_t pool_size
 *   The number of entries in the pool.
 * @param size_t sample_size
 *   The number of entries to draw.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int can_draw_by_weight(const double *weights, const size_t *pool, size_t pool_size, size_t sample_size) {
  double sum = 0.0;
  size_t usable_count = 0;
  for (size_t i = 0; i < pool_size; i++) {
    double weight = weights[pool[i]];
    if (weight < 0.0) {
      return 0;
    }
    if (weight > 0.0) {
      usable_count++;
    }
    sum += weight;
  }
  // An infinite weight, and one that is not a number, makes the sum so too.
  return isfinite(sum) != 0 && sample_size <= usable_count;
}

/**
 * Draw one entry by its weight. At least one has a weight above 0.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const double *weights
 *   The weights.
 * @param const size_t *pool
 *   The indexes of the entries to draw from.
 * @param size_t pool_size
 *   The number of entries in the pool.
 *
 * @return size_t
 *   The position of the entry in the pool.
 */
static size_t draw_by_weight(struct prng *prng, const double *weights, const size_t *pool, size_t pool_size) {
  double sum = 0.0;
  for (size_t i = 0; i < pool_size; i++) {
    sum += weights[pool[i]];
  }
  double uniform = prng_next_double(prng);
  double target = uniform * sum;

  // The sum so far grows only at an entry with a weight above 0. It is the same as
  // the sum at the end, so the target is below it, but for the smallest numbers of
  // all: 0.6 times the smallest double is that double again.
  double sum_so_far = 0.0;
  size_t last_usable = 0;
  for (size_t i = 0; i < pool_size; i++) {
    double weight = weights[pool[i]];
    sum_so_far += weight;
    if (sum_so_far > target) {
      return i;
    }
    if (weight > 0.0) {
      last_usable = i;
    }
  }
  return last_usable;
}

/** {@inheritdoc} */
int prng_sample_weighted(struct prng *prng, const double *weights, size_t *pool, size_t pool_size, size_t sample_size) {
  if (prng == NULL || weights == NULL || pool == NULL) {
    return 1;
  }
  int can_draw = can_draw_by_weight(weights, pool, pool_size, sample_size);
  if (can_draw == 0) {
    return 1;
  }

  // Each step draws one of the entries that aren't drawn yet, and moves it to the end
  // of the sample.
  for (size_t i = 0; i < sample_size; i++) {
    size_t offset = draw_by_weight(prng, weights, pool + i, pool_size - i);
    exchange_entries(pool, i, i + offset);
  }
  return 0;
}

/**
 * The size, in bytes, of one block when two entries change places in a
 * shuffle: a power of two, half a 64-byte cache line, and small enough
 * for a stack buffer.
 */
#define SHUFFLE_BLOCK_SIZE 32

/**
 * Exchange two entries of an array of any type.
 *
 * The entries change places in blocks of SHUFFLE_BLOCK_SIZE bytes, with
 * the remaining bytes in one final smaller block, through a stack buffer.
 * Copying through memcpy() keeps entries at any alignment safe.
 *
 * @param void *items
 *   The array.
 * @param size_t first
 *   The position of one entry.
 * @param size_t second
 *   The position of the other one; a different one.
 * @param size_t item_size
 *   The size of one entry, in bytes.
 */
static void exchange_items(void *items, size_t first, size_t second, size_t item_size) {
  unsigned char *bytes = (unsigned char *)items;
  unsigned char *first_entry = bytes + first * item_size;
  unsigned char *second_entry = bytes + second * item_size;
  unsigned char held[SHUFFLE_BLOCK_SIZE];
  size_t offset = 0;
  // Each block goes from the first entry into the stack buffer, then from
  // the second entry into the first one, then from the buffer into the
  // second one. The block is never 0 bytes, so the offset always grows.
  while (offset < item_size) {
    size_t remaining = item_size - offset;
    size_t chunk_size = (remaining < SHUFFLE_BLOCK_SIZE) ? remaining : SHUFFLE_BLOCK_SIZE;
    memcpy(held, first_entry + offset, chunk_size);
    memcpy(first_entry + offset, second_entry + offset, chunk_size);
    memcpy(second_entry + offset, held, chunk_size);
    offset += chunk_size;
  }
}

/** {@inheritdoc} */
int prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size) {
  if (prng == NULL || items == NULL || item_size == 0) {
    return 1;
  }

  // From the last entry down to the second: one of the first i entries is
  // picked, and it changes places with entry i - 1. The last pick is from
  // 2 entries, so a count of 0 or 1 makes no call at all.
  for (size_t i = count; i > 1; i--) {
    size_t pick = (size_t)prng_next_below(prng, (uint64_t)i);
    // A pick of entry i - 1 itself moves nothing, and is skipped: copying
    // between the two addresses of one entry would overlap, which memcpy()
    // does not allow.
    if (pick != i - 1) {
      exchange_items(items, pick, i - 1, item_size);
    }
  }
  return 0;
}

/** {@inheritdoc} */
uint64_t prng_child_seed(uint64_t seed, uint64_t index) {
  // SplitMix64's output number index from seed, counting from 0: the seed
  // plus (index + 1) steps of the golden-ratio constant, then the mix. Any
  // thread can compute it, so parallel streams are seeded from one seed
  // without sharing state.
  uint64_t steps = index + UINT64_C(1);
  uint64_t offset = steps * splitmix64_golden;
  uint64_t state = seed + offset;
  return splitmix64_mix(state);
}
