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
- **Uniform draws:** doubles in [0, 1), and integers in [0, n) by rejection, so no value is more
  likely than another.
- **Samples without repeats:** `prng_sample()` draws several different numbers from a pool, or
  shuffles all of it.
- **Samples by weight:** `prng_sample_weighted()` draws several different entries, each with a chance by
  its weight, such as a raffle where one person holds more tickets.
- **Shuffle any type:** `prng_shuffle()` shuffles an array of any entry size in place, in blocks of
  32 bytes, and allocates nothing.
- **Seeding again without allocating:** `prng_seed()` refills a generator.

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

- `prng_next_below()` isn't the fast method of Lemire's title, which is his algorithm 5: that one gives
  other numbers from the same outputs.
- Durstenfeld's shuffle starts at the last entry. `prng_sample()` starts at the first one, and stops
  when the sample is full.
- The functions `jump()` and `long_jump()` of the authors' code aren't here. Parallel streams get
  their seeds from `prng_child_seed()`.

## Requirements

You need a C compiler, such as `gcc` or `clang`. This library comes first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [1.0.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v1.0.0) or later | gives the memory, and lets your program replace where it comes from |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libprng/releases). These commands install
version 2.2.0:

1. Download the library and its header:

   ```bash
   VERSION=v2.2.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libprng/releases/download/$VERSION/libprng.so -o /usr/local/lib/libprng.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libprng/$VERSION/include/prng.h -o /usr/local/include/prng.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libprng.so
   ```

To put the library into your program instead, link `libprng.a` from the same release, and
`liballocator.a` after it. To build both yourself, clone the repository and run
`.github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example 1: draw numbers

It makes a generator, draws from it, and derives the seed of a second stream:

```c
#include <inttypes.h>
#include <prng.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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

### Example 2: draw the winners of a raffle

It draws three different tickets out of the numbers 1 to 100:

```c
#include <prng.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  // The pool holds what the sample is drawn from.
  size_t tickets[100];
  for (size_t i = 0; i < 100; i++) {
    tickets[i] = i + 1;
  }

  struct prng *prng = prng_create(42);
  int status = prng_sample(prng, tickets, 100, 3);
  prng_destroy(prng);
  if (status != 0) {
    return EXIT_FAILURE;
  }

  // The sample is at the beginning, in the order in which it was drawn.
  printf("The winners are %zu, %zu and %zu.\n", tickets[0], tickets[1], tickets[2]);
  return EXIT_SUCCESS;
}
```

It prints `The winners are 43, 20 and 22.`

### Example 3: draw by weight

Four people hold 1, 2, 3 and 4 tickets, and two of them win. Nobody wins twice, however many tickets
they hold:

```c
#include <prng.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  const char *names[] = {"Ana", "Ben", "Carla", "Dario"};
  const double tickets[] = {1, 2, 3, 4};
  // The pool holds indexes into the weights.
  size_t people[] = {0, 1, 2, 3};

  struct prng *prng = prng_create(42);
  int status = prng_sample_weighted(prng, tickets, people, 4, 2);
  prng_destroy(prng);
  if (status != 0) {
    return EXIT_FAILURE;
  }
  printf("The winners are %s and %s.\n", names[people[0]], names[people[1]]);
  return EXIT_SUCCESS;
}
```

It prints `The winners are Ana and Carla.`

- **Only the ratio of two weights counts:** 10, 20, 30 and 40 mean the same as 1, 2, 3 and 4.
- **An entry with the weight 0 is never drawn.** A sample can't be larger than the number of the others.
- **Weights that change between two draws:** draw one entry with each call, and give `people + 1` and 3
  for the second one. With the same weights, that gives the same winners as one call.
- **The time** grows with the size of the sample times the size of the pool.

### Example 4: shuffle an array of any type

It shuffles an array of names, and any other entry size works the same way:

```c
#include <prng.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  const char *names[] = {"Ana", "Ben", "Carla", "Dario"};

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
| `struct prng *prng_create(uint64_t seed)` | Creates a generator seeded with `seed`; NULL on failure. |
| `void prng_destroy(struct prng *prng)` | Frees a generator; NULL does nothing. |
| `void prng_seed(struct prng *prng, uint64_t seed)` | Refills an existing generator's state in place, allocating nothing; NULL does nothing. |
| `uint64_t prng_next(struct prng *prng)` | The next raw 64-bit output; 0 for a NULL generator. |
| `double prng_next_double(struct prng *prng)` | The next double in [0, 1), `(next >> 11) * 0x1.0p-53`; 0 for a NULL generator. |
| `uint64_t prng_next_below(struct prng *prng, uint64_t n)` | A uniform integer in [0, n) by rejection; 0 for a NULL generator or `n <= 1`, without consuming a draw. |
| `int prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size)` | Moves `sample_size` different entries of the pool, drawn at random, to its beginning; 1 for a NULL argument or a sample larger than the pool. |
| `int prng_sample_weighted(struct prng *prng, const double *weights, size_t *pool, size_t pool_size, size_t sample_size)` | Moves `sample_size` different entries of the pool, drawn by their weights, to its beginning; the pool holds indexes into `weights`. 1 for a NULL argument, a sample larger than the number of entries with a weight above 0, a weight that is negative, infinite or not a number, or weights whose sum is too large. |
| `int prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size)` | Shuffles `count` entries of `item_size` bytes in place, with Algorithm P: from the last entry down, one of the first `i` entries changes places with entry `i - 1`. 1 for a NULL argument or an `item_size` of 0, changing nothing then, not even the generator. |
| `uint64_t prng_child_seed(uint64_t seed, uint64_t index)` | SplitMix64's output number `index` from `seed`, `mix(seed + (index + 1) * 0x9E3779B97F4A7C15)`: the seed of parallel stream `index`. |

The generator's state is public: `struct prng` holds `uint64_t state[PRNG_STATE_WORDS]`
(`PRNG_STATE_WORDS` is 4), as the reference code's `s[]`. The state is filled with the first four
SplitMix64 outputs of the seed.

The known answers: for seed 0, the first five raw outputs are `99ec5f36cb75f2b4`,
`bf6e1f784956452a`, `1a5f849d4933e6e0`, `6aa594f1262d2d2c` and `bba5ad4a1f842e59`; for seed 42, they
are `15780b2e0c2ec716`, `6104d9866d113a7e`, `ae17533239e499a1`, `ecb8ad4703b360a1` and
`fde6dc7fe2ec5e64`.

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
