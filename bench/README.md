# Contributing benchmarks

See [Benchmarks](../docs/operations/benchmarks.md) for results and reproduction steps.

## Recording a result

`vok bench record SUITE` updates the published file. It accepts a run whose commit anyone can build:

- A run writes a lines file: a head (the commit that the measured programs were built from, whether the tree was
  clean, the machine, the day), then one line per value.
- `record` merges a lines file and nothing else. It refuses a file whose commit is not on `origin/main`.
- A run on a tree with uncommitted changes records too, and says so: the tree is `changed-HASH`, HASH the first 12
  hex digits of the SHA-256 of `git diff --binary HEAD` (tracked files outside `bench/results`), and each row names
  the build `COMMIT+changed-HASH`. Only the commit is public; commit and record again for a row anyone can repeat.
- A run on another machine (a benchmark host) writes the file there. The checkout then records it:
  `VOK_BENCH_REPORTED=FILE bin/vok bench record SUITE`.
- A suite that measures by itself writes that file with `run --size full --lines FILE`. Build the suite with `vok build --release` to run it
  on a machine without a toolchain; VOK_BENCH_BUILD names the commit of the measured programs.
- Every value of a row comes from the same run, in which the programs took turns on one machine. Never put together values
  of different days, and never publish a value that is scaled, projected or estimated. The site refuses a new comparison
  that `record` did not write.

## Citing a public board

A board that publishes the results of many products on one machine can be a suite too: `bench/AREA/NAME/board/suite.vok` calls
`Bench.mainOfBoard`, reads the board and answers the whole file. `vok bench record AREA/NAME/board` refreshes it.

- Read the license of the data first. Cite it only when the license lets a company publish it, and name the license in the row.
- Each row has the source `cited`, a link to the board, the revision that was read, and the machine and the day of the board.
- A row holds the values that the board measured together. A cited value is never compared with one of ours.
- One product has the same `id` in every suite.

`vok bench publish` then makes [VokBench](https://bench.vok.sh) show what `main` holds. It also withdraws a suite whose
file is gone.

## Maintaining a suite

A suite is `bench/AREA/NAME/suite.vok`. It calls `Bench.main` from `vok/bench`.
Use the recorded results for tables in the documentation.

- A benchmark stays while a published result or a document cites it, together with its comparison programs and the
  command that reproduces it. Delete the rest, after its results file or README keeps what it measured.
- Tests and benchmarks share one harness (`tools/harness.vok`) for processes, ports, scratch folders and resource
  readings. Neither `tests/` nor `bench/` imports the other.
- `tests/bench/run.vok` builds every benchmark program, so a benchmark that no longer builds fails a test.
- Answers are compared in Vok. A client for another system speaks its protocol (for example
  PostgreSQL's wire protocol), not a program in another language.
