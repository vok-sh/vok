# The Benchmarks Game programs

Vok programs for the ten tasks of the
[Computer Language Benchmarks Game](https://benchmarksgame-team.pages.debian.net/benchmarksgame/), measured beside the
site's own C, C++, Rust and Go programs on one machine.

**This is our own measurement with the Benchmarks Game's programs and rules. It is not a result of the Benchmarks Game.**
The site measures no new languages.

## The programs

`TASK.vok` is the plain program, in one thread. `TASK-2.vok` and `TASK-3.vok` use every core (`Task.parallel`), and those
with an asterisk also use Vok's SIMD types. The site marks a program with an asterisk for "possible hand-written vector
instructions or unsafe": compare a program with an asterisk to others with one.

| Task | One thread | Every core | Every core, SIMD |
| --- | --- | --- | --- |
| fannkuch-redux 12 | #1 | #2 | \* #3 |
| n-body 50,000,000 | #1 | | |
| spectral-norm 5,500 | #1 | #2 | \* #3 |
| mandelbrot 16,000 | #1 | | \* #2 |
| fasta 25,000,000 | #1 | #2 | |
| k-nucleotide, fasta 25,000,000 | #1 | #2 | |
| reverse-complement, fasta 25,000,000 | #1 | | \* #2 |
| binary-trees 21 | #1 | #2 | |
| pidigits 10,000 | #1 | | |
| regex-redux, fasta 5,000,000 | #1 | #2 | |

They follow the page of each task. No program uses raw memory, turns a check off, or knows its input. In particular:

- **binary-trees** makes one allocation for each node, leaves too, with no pool of its own. #1 uses a class, which the
  garbage collector frees. #2 holds each node in a box (a `Vec` of one item), which its owner frees.
- **k-nucleotide** uses the standard `Map` from its default size.
- **fasta** searches the cumulative probabilities one after the other, and draws the numbers in sequence.
- **pidigits** uses `vok/natural`, the integers of the standard library. The C, C++, Rust and Go programs use GMP.
- **regex-redux** uses `vok/regex`. The C, C++ and Go programs and Rust #7 use PCRE or PCRE2 with its JIT compiler; Rust #6
  uses the `regex` crate.

## The other programs

For each language there is the site's fastest program, and its fastest program with no asterisk, as its pages listed them
on 2026-12-24. They are unchanged. `rivals.vok` builds them from the site's
[archive](https://salsa.debian.org/benchmarksgame-team/benchmarksgame/-/blob/master/public/download/benchmarksgame-sourcecode.zip)
with the flags of the site's build logs, `-march=ivybridge` included: that is the machine of the site.

Some of them do what the site's pages ask new programs not to do, or have less work, and we changed nothing: C #3 of
fasta looks each letter up in a table of all 139,968 random numbers, and the binary-trees of C, C++ and Rust take their
nodes from a memory pool of a library, which the page allows.

## Method

As the site does: each program first runs with its output checked, then several times with its output to `/dev/null` (12 runs
in all on the site), and the time is the lowest elapsed time. In place of BenchExec, `rounds.vok` starts the programs in
turn, so that all of them meet the same machine; GNU time reads the CPU time and the peak memory.

- **Machine.** One Linux machine with an AMD Ryzen 9 5900X (Ubuntu 24.04, Linux 7.0). The site's machine has four cores and
  no SMT, so every program gets four cores with one thread each. No other work runs on these cores or their L3 cache.
- **Output.** `tests/bench/clbg` compares every Vok program with the output that the site publishes for its small argument,
  byte for byte. At the full argument all programs of a task must give the same bytes; for n-body the same numbers to 1e-8,
  which is the site's check.
- **Instruction sets.** A Vok program is one static file for every x86-64 CPU. Its functions with SIMD values also have
  copies for x86-64-v3 and v4, chosen when it runs; here that is AVX2. The other programs are built for Ivy Bridge, which has
  AVX and no AVX2 or FMA. They are also measured built for this CPU (`-march=znver3`, `-C target-cpu=znver3`).
- **Versions.** gcc and g++ 14.2.0, Rust 1.97.1, Go 1.27.5 (the site has Rust 1.84.1 and Go 1.23.1); GMP 6.3.0, PCRE2 10.42,
  TBB 2021.11, APR 1.7.2. Vok programs are built with `--release`.

## Results

Not here yet: the programs are measured with a released Vok, 12 runs each, and the record then goes to `bench/results`.

## Reproduce

```sh
bin/vok run bench/compiler/clbg/rivals.vok SITE RUN ivybridge      # SITE: the unpacked archive; RUN: a new folder
bin/vok build --release bench/compiler/clbg/nbody.vok -o RUN/nbody-vok-1        # and so on, TASK-vok-NUMBER
RUN/fasta-gcc-3 25000000 > RUN/fasta-25000000.txt
RUN/fasta-gcc-3 5000000 > RUN/fasta-5000000.txt
VOK_BENCH_BUILD=COMMIT taskset -c 0-3 bin/vok run bench/compiler/clbg/rounds.vok 12 RUN > runs.txt
VOK_BENCH_REPORTED=runs.txt bin/vok bench record compiler/clbg
```

The C and C++ programs need GMP, APR, TBB, Boost, PCRE2 and klib's `khash.h`; `CC`, `CXX`, `CARGO` and `GO` name the
compilers. The threads of C++ (`std::thread::hardware_concurrency`) count the CPUs of
`/sys/devices/system/cpu/online`, not those of `taskset`. Two of the mandelbrot programs then draw a taller picture, so the
list must show the four CPUs only:

```sh
echo 0-3 > four
unshare -Urm sh -c 'mount --bind four /sys/devices/system/cpu/online && exec taskset -c 0-3 "$@"' sh COMMAND
```
