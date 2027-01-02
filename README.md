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
- **Parallel streams:** `prng_start_stream()` starts the generator of stream `i` from one seed. Any
  thread can do that on its own, so threads share no state.
- **Single draws:** a `double` in [0, 1), and a whole number below a limit, where no number is more
  likely than another.
- **Samples:** `prng_sample_places()` draws several places of an array, and none of them twice.
  `prng_sample()` does it with the entries of a pool, and is the faster one for a large sample.
- **Samples by weight:** `prng_sample_weighted_places()` draws several places, each with a chance by
  its weight, such as songs of which some are played more often. `prng_sample_weighted()` does it
  with a pool.
- **Shuffle any type:** `prng_shuffle()` shuffles an array of any entry size in place, in blocks of
  32 bytes. `prng_shuffle_sizes()` and `prng_shuffle_doubles()` know the size of an entry already.
- **Fits other libraries:** a function that asks for random numbers takes `prng_uniform` as it is.
- **Random numbers between two limits:** `prng_fill_between()` fills an array with them, from this
  generator or from one of your own.
- **No memory:** a generator is a variable of your program. Nothing is allocated, and nothing has to
  be freed.
- **A reason for each refusal:** a function that refuses a call says why, and there is a sentence
  for each reason.

**The numbers aren't for secrets,** such as keys and passwords, nor for a draw that somebody has a
reason to guess, such as a raffle. A few outputs are enough to calculate all the others.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| David Blackman and Sebastiano Vigna, [Scrambled Linear Pseudorandom Number Generators](https://doi.org/10.1145/3460772) (ACM Transactions on Mathematical Software, 2021; also on [arXiv](https://arxiv.org/abs/1805.01407)), figure 4 and tables 2 and 3, and [their code](https://prng.di.unimi.it/xoshiro256starstar.c) (2018) | the generator xoshiro256\*\* and its constants | `prng_next()` |
| the same paper, section 5.3 | a seed of 64 bits fills the state through SplitMix | `prng_start()` |
| Sebastiano Vigna, [SplitMix64](https://prng.di.unimi.it/splitmix.c), his code (2015) | each output of it, and its constants | `prng_child_seed()` |
| Sebastiano Vigna, [A PRNG shootout](https://prng.di.unimi.it/), "Generating uniform doubles in the unit interval" | the upper 53 bits of an output become a `double` | `prng_next_double()` |
| Daniel Lemire, [Fast Random Integer Generation in an Interval](https://doi.org/10.1145/3230636) (ACM Transactions on Modeling and Computer Simulation, 2019; also on [arXiv](https://arxiv.org/abs/1805.10941)), section 3.1 | algorithm 3, the one of OpenBSD: it rejects the lowest outputs, so every number is equally likely | `prng_next_below()` |
| Richard Durstenfeld, [Algorithm 235: Random permutation](https://doi.org/10.1145/364520.364540) (Communications of the ACM, 1964) | the shuffle in place, by exchanges | `prng_sample()`, `prng_sample_places()` |
| Donald E. Knuth, *The Art of Computer Programming*, volume 2: Seminumerical Algorithms, section 3.4.2 | Algorithm P: the Fisher-Yates shuffle, picking one of the entries that are left | `prng_shuffle()` |
| R. L. Plackett, [The Analysis of Permutations](https://doi.org/10.2307/2346567) (Applied Statistics, 1975) | the chance of each order: the weight of an entry, divided by the sum of those that aren't drawn yet. It is known as the Plackett-Luce model | `prng_sample_weighted()`, `prng_sample_weighted_places()` |

What is different:

- `prng_next_below()` isn't the fast method of Lemire's title, which is his algorithm 5: that one
  gives other numbers from the same outputs.
- Durstenfeld's and Knuth's shuffles start at the last entry. `prng_sample()` starts at the first
  one, and stops when the sample is full. `prng_shuffle()` is the same loop with all entries.
- The functions `jump()` and `long_jump()` of the authors' code aren't here. `prng_start_stream()`
  starts a parallel stream with a seed of its own.

## Requirements

You need a C compiler, such as `gcc` or `clang`. The library uses nothing but C's own library.

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program that
uses libprng doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.1](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.1) or later | rotates and mixes the bits of a word, has the step of SplitMix64, and checks a random number |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libprng/releases). These commands install
version 4.1.1:

1. Download the library and its two headers:

   ```bash
   VERSION=v4.1.1
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libprng/releases/download/$VERSION/libprng.so.4 -o /usr/local/lib/libprng.so.4
   sudo ln -sf libprng.so.4 /usr/local/lib/libprng.so
   for header in prng prng_status_codes; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libprng/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libprng.so
   ```

To put the library into your program instead, link `libprng.a` from the same release:

```bash
gcc -o my_program my_program.c libprng.a -lm
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example 1: draw numbers

It starts a generator, draws from it, and starts a second stream:

```c
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <prng.h>

int main(void) {
  // A generator that starts with the seed 42; any 64-bit seed works.
  struct prng prng = prng_start(42);

  // The raw 64-bit output, a double in [0, 1), and an integer in [0, 6).
  uint64_t raw = prng_next(&prng);
  double uniform = prng_next_double(&prng);
  uint64_t die_roll = prng_next_below(&prng, 6);
  printf("raw output:    %" PRIx64 "\n", raw);
  printf("double:        %.17g\n", uniform);
  printf("die roll:      %" PRIu64 "\n", die_roll);

  // Any thread can start its own stream from the same seed.
  struct prng stream = prng_start_stream(42, 1);
  uint64_t first_of_stream = prng_next(&stream);
  printf("stream 1:      %" PRIx64 "\n", first_of_stream);

  return EXIT_SUCCESS;
}
```

It prints:

```text
raw output:    15780b2e0c2ec716
double:        0.37898025066266861
die roll:      5
stream 1:      e57bb14f3a75feed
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

  struct prng prng = prng_start(42);
  enum prng_status status = prng_sample(&prng, participants, 10, 5);
  if (status != PRNG_OK) {
    const char *reason = prng_status_text(status);
    fprintf(stderr, "%s\n", reason);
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

  size_t places[2];
  struct prng prng = prng_start(42);
  enum prng_status status = prng_sample_weighted_places(&prng, weights, 4, places, 2);
  if (status != PRNG_OK) {
    const char *reason = prng_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  printf("The songs are %s and %s.\n", songs[places[0]], songs[places[1]]);
  return EXIT_SUCCESS;
}
```

It prints `The songs are Morning and Lanterns.`

- **Only the ratio of two weights counts:** 10, 20, 30 and 40 mean the same as 1, 2, 3 and 4. For
  that, the sum of the weights that are left has to be at least `DBL_MIN`, about 2.2e-308. If it can
  be smaller, multiply all weights by the same large number, such as 1e300. A sum above
  `DBL_MAX / 2`, about 9.0e307, is refused.
- **A place with the weight 0 is never drawn.** A sample can't be larger than the number of the
  others.
- **Weights that change between two draws:** `prng_sample_weighted()` draws from a pool of entries.
  Draw one entry with each call. Before the next one, add 1 to `pool.entries`, and take 1 from
  `pool.entry_count`. With the same weights, that gives the same sample as one call.
- **The time** grows with the number of weights times the square of the sample. With a pool, it
  grows with the number of weights times the sample.

### Example 4: shuffle an array of any type

It shuffles an array of names, and any other entry size works the same way:

```c
#include <stdio.h>
#include <stdlib.h>
#include <prng.h>

int main(void) {
  const char *names[] = {"Ana", "Ben", "Carla", "Dario"};

  struct prng prng = prng_start(42);
  enum prng_status status = prng_shuffle(&prng, names, 4, sizeof(names[0]));
  if (status != PRNG_OK) {
    const char *reason = prng_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  printf("The shuffled names are %s, %s, %s and %s.\n", names[0], names[1], names[2], names[3]);
  return EXIT_SUCCESS;
}
```

It prints `The shuffled names are Carla, Ben, Dario and Ana.`

For an array of `size_t` or `double`, take `prng_shuffle_sizes()` or `prng_shuffle_doubles()`. They
need no size of an entry, which could change places with the count.

### Example 5: fill an array with random numbers between two limits

It gives the weights of a small model their first values, from -0.1 up to 0.1:

```c
#include <stdio.h>
#include <stdlib.h>
#include <prng.h>

int main(void) {
  double weights[4];
  struct prng prng = prng_start(42);
  enum prng_status status = prng_fill_between(prng_uniform, &prng, -0.1, 0.1, weights, 4);
  if (status != PRNG_OK) {
    const char *reason = prng_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  printf("%.4f %.4f %.4f %.4f\n", weights[0], weights[1], weights[2], weights[3]);
  return EXIT_SUCCESS;
}
```

It prints `-0.0832 -0.0242 0.0360 0.0849`

The first two arguments are the generator: a function that gives numbers from 0 to 1, and what it
gets. So the numbers can also come from a generator of your own.

### Compiling

Save an example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lprng
```

## API

Each function of [`include/prng.h`](include/prng.h) is described there:

| Function | What it does |
|---|---|
| `struct prng prng_start(uint64_t seed)` | starts a generator, or starts one again |
| `struct prng prng_start_stream(uint64_t seed, uint64_t index)` | starts the generator of stream `index` |
| `uint64_t prng_next(struct prng *prng)` | draws a number of 64 bits; 0 without a generator, and for one that nobody started |
| `double prng_next_double(struct prng *prng)` | draws a number in [0, 1), a multiple of 2^-53; NaN without a generator, and for one that nobody started |
| `double prng_uniform(void *generator)` | does the same in the form that other libraries ask for |
| `uint64_t prng_next_below(struct prng *prng, uint64_t limit)` | draws a whole number in [0, `limit`), each one with the same chance; `PRNG_NO_NUMBER` without a generator, for one that nobody started, and for a limit of 0 |
| `enum prng_status prng_fill_between(prng_uniform_function uniform, void *context, double minimum, double maximum, double *values_out, size_t count)` | fills an array with random numbers between two limits |
| `enum prng_status prng_sample(struct prng *prng, size_t *pool, size_t pool_size, size_t sample_size)` | moves `sample_size` entries, drawn at random, to the beginning of the pool |
| `enum prng_status prng_sample_places(struct prng *prng, size_t place_count, size_t *places_out, size_t sample_size)` | draws places of an array, and needs no pool |
| `enum prng_status prng_sample_weighted(struct prng *prng, const struct prng_weighted_pool *pool, size_t sample_size)` | does what `prng_sample()` does, with a chance by weight; the entries are indexes into the weights |
| `enum prng_status prng_sample_weighted_places(struct prng *prng, const double *weights, size_t weight_count, size_t *places_out, size_t sample_size)` | draws places with a chance by weight, and needs no pool |
| `enum prng_status prng_shuffle(struct prng *prng, void *items, size_t count, size_t item_size)` | shuffles an array of any type in place |
| `enum prng_status prng_shuffle_sizes(struct prng *prng, size_t *values, size_t count)` | shuffles an array of `size_t` |
| `enum prng_status prng_shuffle_doubles(struct prng *prng, double *values, size_t count)` | shuffles an array of `double` |
| `uint64_t prng_child_seed(uint64_t seed, uint64_t index)` | gives the seed of stream `index`: output number `index` of SplitMix64, counted from 0 |

The header also has:

| Name | What it is |
|---|---|
| `struct prng` | A generator. Its fields are for the library only. |
| `struct prng_weighted_pool` | What `prng_sample_weighted()` draws from: `const double *weights`, `size_t weight_count`, `size_t *entries` and `size_t entry_count`. |
| `prng_uniform_function` | The type of a generator for `prng_fill_between()`: `double (*)(void *context)`. |
| `PRNG_NO_NUMBER` | What `prng_next_below()` gives when it has no number: `UINT64_MAX`, which is larger than every draw. |
| `PRNG_STATE_WORDS` | How many words the state of a generator has: 4. |

[`include/prng_status_codes.h`](include/prng_status_codes.h) has every answer, and
`prng_status_text()`, which gives the sentence for one. After a refusal nothing has changed, not
even the generator. Only `prng_fill_between()` can stop in the middle, when the generator
gives a wrong number.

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
| `generator.c` | starts a generator, says whether somebody has started one, and draws a number of 64 bits, a `double`, or a whole number below a limit, with xoshiro256\*\* |
| `array.c` | says whether an array of a size can exist, draws entries of an array of any type, exchanges two entries of a pool, and finds an entry of a pool that nobody has made |
| `sample.c` | draws entries of a pool, or places of an array, each one with the same chance |
| `weighted_sample.c` | draws entries of a pool or places of an array, each one with a chance by its weight |
| `shuffle.c` | shuffles an array of any type |
| `fill.c` | fills an array with random numbers between two limits |
| `status_codes.c` | the sentence for each answer |

A file calls only those above it.

**The way of a sample:** `prng_sample()` asks `array.c` whether the pool can exist. For each entry
of the sample, `generator.c` draws a whole number below the number of entries that are left, and
`array.c` exchanges the drawn entry with the first of them. The state of the generator came from
`seed.c`, when your program started it.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 3.2.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libprng by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libprng

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
