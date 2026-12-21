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
| Toolchain (`tools/firstrun`) | Cold check, run, and release build latencies | [`tools/firstrun.json`](https://github.com/vok-sh/vok/blob/main/bench/results/tools/firstrun.json) | [`bench/tools/firstrun/`](https://github.com/vok-sh/vok/tree/main/bench/tools/firstrun/) |
| Live native reload (`compiler/live`) | 37 ms (800 lines), 154 ms (12.5K lines), 680 ms (100K lines) | [`compiler/live.json`](https://github.com/vok-sh/vok/blob/main/bench/results/compiler/live.json) | [`bench/compiler/live/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/live/) |
| Native compute (`compiler/langarena`) | Vok 90.7 vs Rust 90.6 across 50 programs (parity within noise) | [`compiler/langarena.json`](https://github.com/vok-sh/vok/blob/main/bench/results/compiler/langarena.json) | [`bench/compiler/langarena/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/langarena/) |
| JS/TS VM (`compiler/js`) | Vok JS/TS compatibility VM vs Node.js and Bun | [`compiler/js.json`](https://github.com/vok-sh/vok/blob/main/bench/results/compiler/js.json) | [`bench/compiler/js/`](https://github.com/vok-sh/vok/tree/main/bench/compiler/js/) |
| Task scheduling (`runtime/tasks`) | 1M switches in 29 ms vs Go 85 ms; 4.6 KB vs Go 2.6 KB/task | [`runtime/tasks.json`](https://github.com/vok-sh/vok/blob/main/bench/results/runtime/tasks.json) | [`bench/runtime/tasks/`](https://github.com/vok-sh/vok/tree/main/bench/runtime/tasks/) |
| Whole web app (`app/todos`) | VokApp vs Next.js and Rust + React on identical todo app | [`app/todos.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/todos.json) | [`bench/app/todos/`](https://github.com/vok-sh/vok/tree/main/bench/app/todos/) |
| HTTP server (`app/http`) | 94–99% of nginx on plaintext/304/proxy; behind on static/gzip | [`app/http.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/http.json) | [`bench/app/http/`](https://github.com/vok-sh/vok/tree/main/bench/app/http/) |
| HTTP arena (`app/httparena`) | Vok vs actix, Bun, dusty across HTTP scenarios | [`app/httparena.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/httparena.json) | [`bench/app/httparena/`](https://github.com/vok-sh/vok/tree/main/bench/app/httparena/) |
| Server frameworks (`app/frameworks`) | TechEmpower Express/Fastify/Nest on Node/Bun/Deno vs native Vok | [`app/frameworks.json`](https://github.com/vok-sh/vok/blob/main/bench/results/app/frameworks.json) | [`bench/app/frameworks/`](https://github.com/vok-sh/vok/tree/main/bench/app/frameworks/) |
| Local AI & serving (`ai/`) | LLM decode, multi-chat serving vs vLLM/MAX, diffusion | [`ai/serving.json`](https://github.com/vok-sh/vok/blob/main/bench/results/ai/serving.json) · [`ai/llm.json`](https://github.com/vok-sh/vok/blob/main/bench/results/ai/llm.json) | [VokBench](https://bench.vok.sh) |
| VokDB (`db/`) | OLTP, columnar SQL, KV, and vector queries | [`bench/results/db/`](https://github.com/vok-sh/vok/tree/main/bench/results/db) | [`bench/db/`](https://github.com/vok-sh/vok/tree/main/bench/db/) |

## Reading a table

- Each row gives the value of each subject, the day, the machine and the vok commit it was measured at.
- A row marked `migrated` comes from a recorded run before automated suite capture and omits a commit hash.
- On a shared machine, treat a difference under 15% as noise.
- A row where another subject is faster stays in the table.

## Results

### Toolchain

:::bench{suite="tools/firstrun"}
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
| `app/http` | nginx | `NGINX`, `WRK` |
| `app/httparena` | actix, Bun, dusty | `HTTPARENA_WORK` ([README](https://github.com/vok-sh/vok/blob/main/bench/app/httparena/README.md)); network namespaces |
| `app/frameworks` | Node, Bun, Deno | `node`, `bun`, `npm`, `git`, PostgreSQL 16, `WRK`, `JSRT_DENO`; network namespaces; `VOK_LOCAL=1` |
| `runtime/tasks` | Go | `go` |
| `compiler/js` | Node.js, Bun | `NODE`, `BUN` and `JS_PACKAGES` ([README](https://github.com/vok-sh/vok/blob/main/bench/compiler/js/README.md)) |
| `compiler/langarena` | the LangArena board | Rust, timed beside it on the same machine ([README](https://github.com/vok-sh/vok/blob/main/bench/compiler/langarena/README.md)) |

### 3. Run

```sh
bin/vok bench run app/http                   # the whole suite, printed beside the published rows
bin/vok bench compare app/http/plaintext     # one row beside its published value
bin/vok bench run tools/firstrun --size quick
```

`--size quick` uses the smallest input, `std` (the default) the published one, and `full` the largest. Set
`VOK_CPUS` to a CPU list to pin both sides to the same CPUs. A suite that cannot measure a row prints the reason.

## Measuring a change

How to find where a program's time and memory go (`vok profile`), how to compare a change (instructions, CPU time,
release builds) and the rules that past gains came from are in [Measure and improve performance](../guides/performance.md).
