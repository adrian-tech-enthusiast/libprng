# libprng

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libprng/actions/workflows/unit-tests.yml) |

A C library for pseudo-random numbers that can be repeated: the same seed gives the same numbers on
every machine and with any number of threads. The generator is xoshiro256\*\* from the paper
[Scrambled Linear Pseudorandom Number Generators](https://doi.org/10.1145/3460772) by Blackman and
Vigna, seeded with [SplitMix64](https://prng.di.unimi.it/splitmix.c).

## Features

- **Known answers:** the first outputs for the seeds 0 and 42 are fixed in the tests, and listed
  below.
- **Parallel streams:** `prng_child_seed()` gives the seed of stream `i` from one seed. Any thread
  can compute it, so threads share no state.
- **Single draws:** a `double` in [0, 1), and a whole number below a limit, where no number is more
  likely than another.
- **Samples:** `prng_sample()` draws several entries of a pool, and none of them twice.
- **Samples by weight:** `prng_sample_weighted()` draws several entries, each with a chance by its
  weight, such as songs of which some are played more often.
- **Shuffle any type:** `prng_shuffle()` shuffles an array of any entry size in place, in blocks of
  32 bytes, and allocates nothing.
- **Seeding again without memory:** `prng_seed()` starts a generator anew.

**The numbers aren't for secrets,** such as keys and passwords, nor for a draw that somebody has a
reason to guess, such as a raffle. A few outputs are enough to calculate all the others.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| David Blackman and Sebastiano Vigna, [Scrambled Linear Pseudorandom Number Generators](https://doi.org/10.1145/3460772) (ACM Transactions on Mathematical Software, 2021; also on [arXiv](https://arxiv.org/abs/1805.01407)), figure 4 and tables 2 and 3, and [their code](https://prng.di.unimi.it/xoshiro256starstar.c) (2018) | the generator xoshiro256\*\* and its constants | `prng_next()` |
| the same paper, section 5.3 | a seed of 64 bits fills the state through SplitMix | `prng_create()`, `prng_seed()` |
| Sebastiano Vigna, [SplitMix64](https://prng.di.unimi.it/splitmix.c), his code (2015) | each output of it, and its constants | `prng_child_seed()` |
| Sebastiano Vigna, [A PRNG shootout](https://prng.di.unimi.it/), "Generating uniform doubles in the unit interval" | the upper 53 bits of an output become a `double` | `prng_next_double()` |
| Daniel Lemire, [Fast Random Integer Generation in an Interval](https://doi.org/10.1145/3230636) (ACM Transactions on Modeling and Computer Simulation, 2019; also on [arXiv](https://arxiv.org/abs/1805.10941)), section 3.1 | algorithm 3, the one of OpenBSD: it rejects the lowest outputs, so every number is equally likely | `prng_next_below()` |
| Richard Durstenfeld, [Algorithm 235: Random permutation](https://doi.org/10.1145/364520.364540) (Communications of the ACM, 1964) | the shuffle in place, by exchanges | `prng_sample()` |
| Donald E. Knuth, *The Art of Computer Programming*, volume 2: Seminumerical Algorithms, section 3.4.2 | Algorithm P: the Fisher-Yates shuffle from the last entry down, picking one of the first `i` entries | `prng_shuffle()` |
| R. L. Plackett, [The Analysis of Permutations](https://doi.org/10.2307/2346567) (Applied Statistics, 1975) | the chance of each order: the weight of an entry, divided by the sum of those that aren't drawn yet. It is known as the Plackett-Luce model | `prng_sample_weighted()` |

What is different:

- `prng_next_below()` isn't the fast method of Lemire's title, which is his algorithm 5: that one
  gives other numbers from the same outputs.
- Durstenfeld's shuffle starts at the last entry. `prng_sample()` starts at the first one, and stops
  when the sample is full.
- The functions `jump()` and `long_jump()` of the authors' code aren't here. Parallel streams get
  their seeds from `prng_child_seed()`.

## Requirements

You need a C compiler, such as `gcc` or `clang`. This library comes first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.2.1](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.2.1) or later | gives the memory, and lets your program replace where it comes from |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program that
uses libprng doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.5.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.5.0) or later | rotates and mixes the bits of a word |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libprng/releases). These commands install
version 3.0.3:

1. Download the library and its header:

   ```bash
   VERSION=v3.0.3
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libprng/releases/download/$VERSION/libprng.so -o /usr/local/lib/libprng.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libprng/$VERSION/include/prng.h -o /usr/local/include/prng.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libprng.so
   ```

To put the library into your program instead, download `libprng.a` from the same release, and
`liballocator.a` from the one of liballocator, and link them in this order:

```bash
gcc -o my_program my_program.c libprng.a liballocator.a
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example 1: draw numbers

It makes a generator, draws from it, and derives the seed of a second stream:

```c
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <prng.h>

int main(void) {
  // A generator seeded with 42; any 64-bit seed works.
  struct prng *prng = prng_create(42);
  if (prng == NULL) {
    fprintf(stderr, "Failed to create the generator.\n");
    return EXIT_FAILURE;
  }

  // The raw 64-bit output, a double in [0, 1), and an integer in [0, 6).
  uint64_t raw = prng_next(prng);
  double uniform = prng_next_double(prng);
  uint64_t die_roll = prng_next_below(prng, 6);
  printf("raw output:    %" PRIx64 "\n", raw);
  printf("double:        %.17g\n", uniform);
  printf("die roll:      %" PRIu64 "\n", die_roll);

  prng_destroy(prng);

  // Any thread can derive the seed of its own stream from the same seed.
  uint64_t stream_seed = prng_child_seed(42, 1);
  printf("stream 1 seed: %" PRIx64 "\n", stream_seed);

  return EXIT_SUCCESS;
}
```

It prints:

```text
raw output:    15780b2e0c2ec716
double:        0.37898025066266861
die roll:      5
stream 1 seed: 28efe333b266f103
```

### Example 2: put the participants of a study into two groups

It draws 5 of 10 participants. They get the new treatment, and the others get the usual one:

```c
#include <stdio.h>
#include <stdlib.h>
#include <prng.h>

int main(void) {
  // The pool holds the numbers of the participants.
  size_t participants[10];
  for (size_t i = 0; i < 10; i++) {
    participants[i] = i + 1;
  }

  // Without memory there is no generator, and prng_sample() returns 1 then. So one question
  // about the status is enough.
  struct prng *prng = prng_create(42);
  int status = prng_sample(prng, participants, 10, 5);
  prng_destroy(prng);
  if (status != 0) {
    return EXIT_FAILURE;
  }

  // The sample is at the beginning, and the others are behind it.
  printf("New treatment:  ");
  for (size_t i = 0; i < 5; i++) {
    printf(" %zu", participants[i]);
  }
  printf("\nUsual treatment:");
  for (size_t i = 5; i < 10; i++) {
    printf(" %zu", participants[i]);
  }
  printf("\n");
  return EXIT_SUCCESS;
}
```

It prints:

```text
New treatment:   3 2 4 8 9
Usual treatment: 6 7 1 5 10
```

### Example 3: draw by weight

A player picks two of four songs. A song with the weight 4 comes first four times as often as one
with the weight 1:

```c
#include <stdio.h>
#include <stdlib.h>
#include <prng.h>

int main(void) {
  const char *songs[] = {"Morning", "Harbor", "Lanterns", "Rain"};
  const double weights[] = {1, 2, 3, 4};

  // The pool: four weights, and four entries that are indexes into them.
  size_t entries[] = {0, 1, 2, 3};
  struct prng_weighted_pool pool = {
    .weights = weights,
    .weight_count = 4,
    .entries = entries,
    .entry_count = 4,
  };

  // Without a generator, prng_sample_weighted() returns 1.
  struct prng *prng = prng_create(42);
  int status = prng_sample_weighted(prng, &pool, 2);
  prng_destroy(prng);
  if (status != 0) {
    return EXIT_FAILURE;
  }
  printf("The songs are %s and %s.\n", songs[entries[0]], songs[entries[1]]);
  return EXIT_SUCCESS;
}
```

It prints `The songs are Morning and Lanterns.`

- **Only the ratio of two weights counts:** 10, 20, 30 and 40 mean the same as 1, 2, 3 and 4. For
  that, the sum of the weights that are left has to be at least `DBL_MIN`, about 2.2e-308. If it can
  be smaller, multiply all weights by the same large number, such as 1e300. A sum above
  `DBL_MAX / 2`, about 9.0e307, is refused.
- **An entry with the weight 0 is never drawn.** A sample can't be larger than the number of the
  others.
- **Weights that change between two draws:** draw one entry with each call. Before the next one, add
  1 to `pool.entries`, and take 1 from `pool.entry_count`. With the same weights, that gives the
  same entries as one call.
- **The time** grows with the size of the sample times the size of the pool.

### Example 4: shuffle an array of any type

It shuffles an array of names, and any other entry size works the same way:

```c
#include <stdio.h>
#include <stdlib.h>
#include <prng.h>

int main(void) {
  const char *names[] = {"Ana", "Ben", "Carla", "Dario"};

  // Without a generator, prng_shuffle() returns 1.
  struct prng *prng = prng_create(42);
  int status = prng_shuffle(prng, names, 4, sizeof(names[0]));
  prng_destroy(prng);
  if (status != 0) {
    return EXIT_FAILURE;
  }
  printf("The shuffled names are %s, %s, %s and %s.\n", names[0], names[1], names[2], names[3]);
  return EXIT_SUCCESS;
}
```

It prints `The shuffled names are Dario, Ben, Ana and Carla.`

### Compiling

Save an example as `my_program.c`, and link it with both libraries:

```bash
gcc -o my_program my_program.c -lprng -lallocator
```

## API

Each function is described in [`include/prng.h`](include/prng.h).

| Function | What it does |
|---|---|
| `struct prng* prng_create(uint64_t seed)` | Creates a generator. Gives `NULL` when the memory is missing. |
| `void prng_destroy(struct prng *prng)` | Frees a generator; `NULL` does nothing. |
| `int prng_seed(struct prng *prng, uint64_t seed)` | Starts a generator anew, without any memory, and returns 0. Returns 1 without a generator. |
| `uint64_t prng_next(struct prng *prng)` | Draws a number of 64 bits. Gives 0 without a generator. |
| `double prng_next_double(struct prng *prng)` | Draws a number in [0, 1), a multiple of 2^-53. Gives `NAN` without a generator. |
| `uint64_t prng_next_below(struct prng *prng, uint64_t limit)` | Draws a whole number in [0, `limit`), each one with the same chance. Gives `PRNG_NO_NUMBER` without a generator, and for a limit of 0. |
| `int prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size)` | Moves `sample_size` entries, drawn at random, to the beginning of the pool, and returns 0. |
| `int prng_sample_weighted(struct prng *prng, const struct prng_weighted_pool *pool, size_t sample_size)` | Does the same with a chance by weight. The entries are indexes into the weights. |
| `int prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size)` | Shuffles an array of any type in place, and returns 0. |
| `uint64_t prng_child_seed(uint64_t seed, uint64_t index)` | Gives the seed of stream `index`: output number `index` of SplitMix64, counted from 0. |

The header also has one struct with fields, and one constant:

| Name | What it is |
|---|---|
| `struct prng_weighted_pool` | What `prng_sample_weighted()` draws from: `const double *weights`, `size_t weight_count`, `size_t *entries` and `size_t entry_count`. |
| `PRNG_NO_NUMBER` | What `prng_next_below()` gives when it has no number: `UINT64_MAX`, which is larger than every draw. |

`prng_sample()`, `prng_sample_weighted()` and `prng_shuffle()` return 1 for a call that can't be
right, and change nothing then, not even the generator. The header names each case.

A generator has 2^64 seeds. So right after a seed, not every order of more than 20 entries can come
up, and not every ordered sample of 10 out of 100.

The known answers: for seed 0, the first five raw outputs are `99ec5f36cb75f2b4`,
`bf6e1f784956452a`, `1a5f849d4933e6e0`, `6aa594f1262d2d2c` and `bba5ad4a1f842e59`; for seed 42, they
are `15780b2e0c2ec716`, `6104d9866d113a7e`, `ae17533239e499a1`, `ecb8ad4703b360a1` and
`fde6dc7fe2ec5e64`.

## How it is built

| File | What it does |
|---|---|
| `seed.c` | makes the seed of each stream from one seed, with SplitMix64 |
| `generator.c` | creates a generator and seeds it, and draws a number of 64 bits, a `double`, or a whole number below a limit, with xoshiro256\*\* |
| `array.c` | says whether an array of a size can exist, and exchanges two entries of a pool |
| `sample.c` | draws entries of a pool, each one with the same chance |
| `weighted_sample.c` | draws entries of a pool, each one with a chance by its weight |
| `shuffle.c` | shuffles an array of any type |

A file calls only those above it. `generator.h` says what a generator holds.

**The way of a sample:** `prng_sample()` asks `array.c` whether the pool can exist. For each entry
of the sample, `generator.c` draws a whole number below the number of entries that are left, and
`array.c` exchanges the drawn entry with the first of them. The state of the generator came from
`seed.c`, when your program created it or seeded it.

## From version 2 to version 3

The same seed gives the same numbers as before, and the same samples and orders.

| Version 2 | Version 3 |
|---|---|
| A generator could stand on the stack, and its state was public | `prng_create()` makes every generator; the compiler reports each other use |
| `prng_sample_weighted(prng, weights, pool, pool_size, sample_size)` | `prng_sample_weighted(prng, &pool, sample_size)`; the compiler reports each old call |
| An entry that isn't an index into the weights read behind them | The call returns 1 |
| A count that no array can have, such as `(size_t)-1`, was accepted | The call returns 1 |
| `prng_next_below()` gave 0 without a generator and for a limit of 0 | It gives `PRNG_NO_NUMBER`, which is larger than every draw |
| `prng_next_double()` gave 0 without a generator | It gives `NAN` |
| `prng_seed()` returned nothing | It returns 0, or 1 without a generator; old calls still compile |
| `PRNG_STATE_WORDS` was in the header | It isn't any more; the compiler reports each use |

A draw by weight before and after:

```diff
-int status = prng_sample_weighted(prng, weights, entries, 4, 2);
+struct prng_weighted_pool pool = {
+  .weights = weights,
+  .weight_count = 4,
+  .entries = entries,
+  .entry_count = 4,
+};
+int status = prng_sample_weighted(prng, &pool, 2);
```

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
