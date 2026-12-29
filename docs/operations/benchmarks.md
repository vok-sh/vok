---
description: Published measurements of the Vok toolchain, VokApp and the language against widely used tools, and how to reproduce each one.
---
# Benchmarks

This page holds the published measurements of the Vok toolchain, VokApp and the language against the tools they
replace, and the steps to reproduce each one. Every recorded result is committed as JSON under
[`bench/results/`](https://github.com/vok-sh/vok/tree/main/bench/results), including inference, database, and agent suites.
All results are self-measured on our hardware. None is an official submission to a public leaderboard unless its table says so.

## Results at a glance

View the rendered [live tables on vok.sh](https://vok.sh/docs/operations/benchmarks), or open the recorded JSON files, machine details, and test conditions directly in [`bench/results/`](https://github.com/vok-sh/vok/tree/main/bench/results) on GitHub:

| Suite | Summary | Recorded JSON | How to reproduce |
| --- | --- | --- | --- |
| Toolchain (`tools/firstrun`) | First run, repeat run, and test in a fresh project | [`tools/firstrun.json`](https://github.com/vok-sh/vok/blob/main/bench/results/tools/firstrun.json) | [`bench/tools/firstrun/`](https://github.com/vok-sh/vok/tree/main/bench/tools/firstrun/) |
| Standard library (`sdk/hot`) | JSON, compression, and hashes in Vok, Go, and Rust | [`sdk/hot.json`](https://github.com/vok-sh/vok/blob/main/bench/results/sdk/hot.json) | [`bench/sdk/hot/`](https://github.com/vok-sh/vok/tree/main/bench/sdk/hot/) |
| Live native reload (`compiler/live`) | {{bench.compiler-live.app.vok}} (800 lines), {{bench.compiler-live.large.vok}} (12.5K lines), {{bench.compiler-live.huge.vok}} (100K lines) | [`compiler/live.json`](https://github.com/vok-sh/vok/blob/main/bench/results/compiler/live.json) | [`bench/compiler/live/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/live/) |
| LLM on one RTX 5090 (`ai/serving/questions`) | Qwen4-35B-A3B on Vok and Basalt, 1 to 32 chats | [`ai/serving/questions.json`](https://github.com/vok-sh/vok/blob/main/bench/results/ai/serving/questions.json) | [`bench/ai/serving/questions/`](https://github.com/vok-sh/vok/tree/main/bench/ai/serving/questions/) |
| Native compute (`compiler/langarena`) | The 50 programs of LangArena beside Goose, C and Rust, our own measurement | [`compiler/langarena.json`](https://github.com/vok-sh/vok/blob/main/bench/results/compiler/langarena.json) | [`bench/compiler/langarena/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/langarena/) |
| JS/TS VM (`compiler/js`) | Vok JS/TS compatibility VM vs Node.js and Bun | [`compiler/js.json`](https://github.com/vok-sh/vok/blob/main/bench/results/compiler/js.json) | [`bench/compiler/js/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/js/) |
| VM programs (`vm/programs`) | JavaScript and Python programs on Vok and the reference engines | [`vm/programs.json`](https://github.com/vok-sh/vok/blob/main/bench/results/vm/programs.json) | [`bench/vm/`](https://github.com/vok-sh/vok/tree/main/bench/vm/) |
| Task scheduling (`runtime/tasks`) | 1M hot switches & 100k task memory beside Go and Rust (Tokio) ([VokBench](https://bench.vok.sh/languages/tasks)) | [`runtime/tasks.json`](https://github.com/vok-sh/vok/blob/main/bench/results/runtime/tasks.json) | [`bench/runtime/tasks/`](https://github.com/vok-sh/vok/tree/main/bench/runtime/tasks/) |
| Whole web app (`app/todos`) | VokApp vs Next.js and Rust + React on identical todo app | [`app/todos.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/todos.json) | [`bench/app/`](https://github.com/vok-sh/vok/tree/main/bench/app/) |
| HTTP server (`app/http`) | Vok beside nginx and Caddy across 8 HTTP/TLS workloads ([VokBench](https://bench.vok.sh/web/http)) | [`app/http.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/http.json) | [`bench/app/http/`](https://github.com/vok-sh/vok/tree/main/bench/app/http/) |
| HTTP arena (`app/httparena`) | Vok vs actix, Bun, dusty across HTTP scenarios | [`app/httparena.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/httparena.json) | [`bench/app/httparena/`](https://github.com/vok-sh/vok/tree/main/bench/app/httparena/) |
| Server frameworks (`app/frameworks`) | TechEmpower Express/Fastify/Nest on Vok JS VM, Node, Bun, Deno, and Vok native ([VokBench](https://bench.vok.sh/web/frameworks)) | [`app/frameworks.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/frameworks.json) | [`bench/app/frameworks/`](https://github.com/vok-sh/vok/tree/main/bench/app/frameworks/) |
| Local AI & serving (`ai/`) | LLM decode, multi-chat serving vs vLLM/MAX, diffusion | [`ai/serving.json`](https://github.com/vok-sh/vok/blob/main/bench/results/ai/serving.json) · [`ai/llm.json`](https://github.com/vok-sh/vok/blob/main/bench/results/ai/llm.json) | [VokBench](https://bench.vok.sh) |
| VokDB (`db/`) | ClickBench, TPC-H, SSB, OLAP, typed records, KV, BM25 search, and pgbench ([VokBench](https://bench.vok.sh/databases)) | [`bench/results/db/`](https://github.com/vok-sh/vok/tree/main/bench/results/db) | [`bench/db/`](https://github.com/vok-sh/vok/tree/main/bench/db/) |

## Reading a table

- Each row gives the value of each subject, the day, the machine and the vok commit it was measured at.
- A comparison is one run that measured every side on one machine. Scaled and estimated values are no rows.
- A row marked `migrated` comes from an older page, without a commit. VokBench shows it, and does not compare or count it.
- A row marked `cited` comes from a public board, which measured it on its own machine. It links to the board, and it is not
  compared with a row of ours.
- On a shared machine, treat a difference under 15% as noise.
- A row where another subject is faster stays in the table.

## Results

### Toolchain

The December 29 first-run measurements used a source checkout. A fresh cache rebuilds SDK modules, as the build log
shows. These times describe that source-checkout workflow.

:::bench{suite="tools/firstrun"}
:::

### Standard library

:::bench{suite="sdk/hot"}
:::

### Web: a whole app against Next.js and Rust + React

The same app on VokApp and on each comparison stack, with the same pages, actions, session token and data.

:::bench{suite="app/todos"}
:::

### HTTP server

:::bench{suite="app/httparena"}
:::

:::bench{suite="app/http"}
:::

### Server frameworks

TechEmpower's Express, Fastify and Nest apps, unchanged, under each JavaScript runtime, beside Vok's native server
of the same tests ([README](https://github.com/vok-sh/vok/blob/main/bench/app/frameworks/README.md)).

:::bench{suite="app/frameworks"}
:::

### Live updates

:::bench{suite="compiler/live"}
:::

### Language

:::bench{suite="compiler/langarena"}
:::

:::bench{suite="runtime/tasks"}
:::

:::bench{suite="compiler/js"}
:::

### Virtual machine

The Vok VM matched the reference output on 20 of 23 programs. The `chaos`, `go`, and `raytrace` Python programs exited
with an error on Vok, so these rows show the CPython times only.

:::bench{suite="vm/programs"}
:::

### Localization

Measured 2026-10-19 on our benchmark machine (release build, 20,000 requests each, shared host): the example site `tests/app/i18n` (two pages, one
component, a plural, a picker; English, Japanese, Korean, Polish).

| Request | Time | Bytes |
| --- | --- | --- |
| Same pages, no catalogs | 7.8 µs | 872 |
| English page of the four-language site | 10.4 µs | 1322 |
| Korean page | 12.1 µs | 1384 |
| Japanese page (one message translated) | 12.2 µs | 1343 |

The extra time is the site's own extra work, not the messages: the picker's three more links, four `hreflang` links (0.34 µs), the
negotiation (0.23 µs for `/`, 0.6 µs for `/ko`) and link localization (0.44 µs). A translated message costs one integer comparison.
`L.locale("ko")` takes 3.3 µs and Accept-Language matching 3.0 µs (binary search over the sorted CLDR tables; it was 16 µs).

### VokDB: analytics

VokDB and DuckDB 2.0.1 run on the same machine with the same data. Each round starts VokDB with an empty function cache
and the general query loops built by `tools/db/warm.vok`. The VokDB build at `b8fe576b04` linked 462 general loops. The
summary is the geometric mean of VokDB's time divided by DuckDB's time over hot queries that take DuckDB at least 1 ms.

| Suite | VokDB / DuckDB |
| --- | ---: |
| ClickBench, 10M rows, 43 queries | {{bench.db-clickbench.10m-geomean.vokdb}} |
| SSB SF10, 13 queries | {{bench.db-ssb.sf10-geomean.vokdb}} |
| TPC-H SF10, 22 queries | {{bench.db-tpch.sf10-geomean.vokdb}} |

Each value is the median of five rounds. The engines take turns going first. The `first` rows report the first query
execution in each round, and the other rows report hot executions.

The full ClickBench driver (`bench/db/clickbench/official.vok`) records no result unless every query has three finite
times, load time and data size are present, and the concurrent run reports positive QPS and zero errors. Its untimed
answer check adds output columns as tie breakers to the original ordering, with explicit NULL ordering, before LIMIT
and OFFSET. It compares typed CSV cells against DuckDB: integers, decimals and text exactly, and finite floats within
1e-12 absolute or 1e-9 relative error. NULL and empty text are distinct. The timed queries remain ClickBench's originals.
TPC-H and ClickBench share that comparison in `bench/db/answer.vok`. A local result does not submit a benchmark.

:::bench{suite="db/clickbench"}
:::

:::bench{suite="db/ssb"}
:::

:::bench{suite="db/tpch"}
:::

:::bench{suite="db/olap"}
:::

### VokDB: typed records in a program

One million typed records go in through `Db.insertAll` and come back through `Query`, with VokDB main at `b8fe576b0` in
the program's process, in memory and on disk, beside DuckDB 2.0.1 on the same machine (`bench/db/records/README.md`).
DuckDB's in-memory open time is outside its timer. Its whole-millisecond timer rounds the in-memory `sum-range` to zero.

:::bench{suite="db/records"}
:::

### VokDB: transactions and durability

The December 29 pgbench run used a ZFS scratch directory. The December 26 run used ext4. With both VokDB builds run
on ZFS, the median 16-client throughput was 773 tps for 0.6.1 and {{bench.db-pgbench.tpcb16.vokdb}} for main at `b8fe576b04`. PostgreSQL 19.0
measured 355 and 363 tps in those two runs.

:::bench{suite="db/pgbench"}
:::

:::bench{suite="db/reliability"}
:::

### VokDB: Redis protocol

:::bench{suite="db/kv"}
:::

### VokDB: full-text search

:::bench{suite="db/search"}
:::

### AI inference

For current verified cross-engine LLM runs, see [VokBench](https://bench.vok.sh/) and [Local AI inference](https://vok.sh/inference).

:::vokbench-table{data="vokbench" model="qwen4-35b-a3b"}
**Qwen4-35B-A3B** (NVFP4, verified VokBench runs):
:::

The suites below are historical in-repo measurements (`bench/results/ai/`):

:::bench{suite="ai/llm"}
:::

:::bench{suite="ai/serving"}
:::

:::bench{suite="ai/diffusion"}
:::

### Image classifier

The four sizes of the image safety classifier on `@vok/ai/onnx/network`.

Measured on 8 CPUs of a busy Ryzen AI Max+ 395 (2026-11-12, a release build, the best of 12 runs, the picture
resized before): the probabilities of the four sizes are the reference runtime's (ONNX Runtime) within 0.000001 on
the same input, and one picture takes 7.2 ms (XS), 9.0 ms (S), 12 ms (M) and 21.5 ms (L); on one CPU 19, 26, 35 and
83 ms. The reference runtime takes 5.0, 5.5, 7.5 and 11.8 ms with 8 threads and 9, 14, 20 and 40 ms with one. The
three convolutions of a block run as one node on a picture kept pixel first (XS: 204 nodes). What is left is in
the product kernel itself (about 75 to 90 GMAC/s on one CPU; the reference reaches about 90 on the largest
graph and loses less around it) and in the copies of each task's part into the result. A build that is not a
release (`run --fast`, a test) has no AVX-512 copy of the vector kernels and takes about 20 times longer.

On an RTX 4070 Ti SUPER the probabilities are the CPU's within 0.0000001 and one picture takes 21 ms (XS) to
31 ms (L): a node is a kernel launch, and these graphs are small.

### Agents

The Vok agent harness (`@vok/ai/agent`) against Codex CLI, on the same model, the same 89 tasks of
Terminal-Bench 2.1, and the same containers and time limits. Cost is the counted tokens at the model's list price.

:::bench{suite="agent/terminal"}
:::

## Reproducing a result

### 1. Get the same build

Each row names its commit. Measure that commit, or a later one:

```sh
git clone https://github.com/vok-sh/vok && cd vok
git checkout COMMIT
bin/vok bench list                 # every suite and its published file
bin/vok bench show app/http        # the published rows, with their machine and commit
```

An installed toolchain ([Quickstart](../quickstart.md)) includes the suites that need no product source.
`vok bench list` shows which ones those are.

### 2. Install what the suite needs

| Suite | Compared with | Needs |
| --- | --- | --- |
| `tools/firstrun`, `compiler/live` | — | nothing |
| `app/http` | nginx, Caddy | `NGINX`, `CADDY`, `WRK` |
| `app/httparena` | actix, Bun, dusty | `HTTPARENA_WORK` ([README](https://github.com/vok-sh/vok/blob/main/bench/app/httparena/README.md)); network namespaces |
| `app/frameworks` | Node, Bun, Deno | `node`, `bun`, `npm`, `git`, PostgreSQL, `WRK`, `JSRT_DENO`; network namespaces; `VOK_LOCAL=1` |
| `runtime/tasks` | Go, Rust (Tokio) | `go`, `cargo` |
| `compiler/js` | Node.js, Bun | `NODE`, `BUN` and `JS_PACKAGES` ([README](https://github.com/vok-sh/vok/blob/main/bench/compiler/js/README.md)) |
| `compiler/langarena` | Goose, C, Rust | `clang`, `rustc`, `goose` timed beside Vok on the same machine ([README](https://github.com/vok-sh/vok/blob/main/bench/compiler/langarena/README.md)) |

### 3. Run

```sh
bin/vok bench run app/http                   # the whole suite, printed beside the published rows
bin/vok bench compare app/http/plaintext     # one row beside its published value
bin/vok bench run tools/firstrun --size quick
```

`--size quick` uses the smallest input, `std` (the default) the published one, and `full` the largest. Set
`VOK_CPUS` to a CPU list to pin both sides to the same CPUs. A suite that cannot measure a row prints the reason.

Development runs are kept privately. The CLI saves them to the local queue before sending them. `vok bench login`
sends the queued runs once you sign in as a maker. `vok bench keep` retries delivery and `vok bench log` reads the
history. For `ai/endpoint`, pass `--model-id ID` after `--` when the server uses a different name from the site's
public catalog. The private record keeps the catalog model, engine version, workload and card without command text
or server addresses. Use `--submit` for the existing public submission flow.

## Measuring a change

How to find where a program's time and memory go (`vok profile`), how to compare a change (instructions, CPU time,
release builds) and the rules that past gains came from are in [Measure and improve performance](../guides/performance.md).
