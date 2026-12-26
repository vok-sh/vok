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
- Results that prove wrong or cannot be repeated get the field `"withdrawn": "WHY"` in their file. The file stays, `vok bench publish` takes
  the suite off the site, and no page shows it. A new run keeps the field: remove it when the new results are checked.

## What a complete record has

`vok bench check` says what each published file lacks. A row of our own needs two or more products, a version for each, the machine, the
day, a clean commit, the exact command, and three or more runs of each value. A cited row needs its link, day, machine and license.
`vok bench record` writes the command itself; a program that is no suite takes it from `VOK_BENCH_COMMAND`.

[`comparisons/`](comparisons) explains four comparisons to a reader who does not know them: each product's version, newest release and
settings, how it ran, a plain name for each row, what must be measured again, and what the numbers do not tell. A value that was not
kept is `null`.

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

A toolchain release ships each suite that needs no source checkout, with what `suite.vok` reaches: its imports, and the
files that it names by `Bench.file("app/http/server.vok")` and `Bench.program(...)`. Give those functions a literal path from
`bench/`. A folder brings all its files. A suite that needs another part of the checkout names it by
`Bench.source("vm/package.json")`, and stays in the checkout.

- A benchmark stays while a published result or a document cites it, together with its comparison programs and the
  command that reproduces it. Delete the rest, after its results file or README keeps what it measured.
- Tests and benchmarks share one harness (`tools/harness.vok`) for processes, ports, scratch folders and resource
  readings. Neither `tests/` nor `bench/` imports the other.
- `tests/bench/run.vok` builds every benchmark program, so a benchmark that no longer builds fails a test.
- Answers are compared in Vok. A client for another system speaks its protocol (for example
  PostgreSQL's wire protocol), not a program in another language.

## The VokDB of the ClickBench, TPC-H and SSB rows

The server is the `vok db` of the release, as everyone installs it, and each round starts it with a new, empty function cache:

```sh
VOK_STORE=off VOK_CACHE=$(mktemp -d) vok db --dir data --port 5433
```

`SELECT kernel_units_linked, kernel_misses, kernel_runs FROM pg_stat_vokdb` is checked in each round by `db/engine/hot.vok`.
A release links the general compiled query loops built by `tools/db/warm.vok` (every operator over every column type on a synthetic table, never the benchmark queries; 473 loops in 0.6.1). Query shapes not among those general loops compile in the background when the server first meets them (`kernel_misses`), and its interpreter runs the query until they are ready, so the first run of a query includes the interpreter. The first run of a query and its hot runs are separate rows, for both products.
