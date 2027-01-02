---
description: Turn a whole documentation site into clean Markdown on your own computer with Vok, including fair 5-round results against fcb 0.7.0, where fcb wins, repeatable commands, and comparison with other popular crawlers.
---
# A Whole Docs Site to Clean Markdown on Your Own Computer

**Who wrote this and where others win:** I build [Vok](https://github.com/vok-sh/vok), so treat our own benchmark run accordingly. On a 248-page saved documentation corpus over a clean, stall-free loopback origin, Vok's local HTML-to-Markdown server (`examples/scrape/main.vok`) leads `fcb 0.7.0` on median throughput (`1.78×` at `c=1`, `1.69×` at `c=16`, `1.63×` at `c=64`) and median/p99 latency — **but `fcb 0.7.0` wins in several concrete areas you should weigh first**:

1. **Memory under load:** `fcb 0.7.0` holds a steady **112.2–113.6 MiB RSS** across `c=1`, `c=16`, and `c=64`. Vok climbs from **129.3 MiB** (`c=1`) to **165.2 MiB** (`c=16`) and **193.8 MiB** (`c=64`) under load (idle RSS is `3.7 MiB` vs `9.2 MiB`; post-race RSS settles to `110.0 MiB` vs `114.8 MiB`).
2. **Max tail latency at `c=16` and `c=64`:** `fcb 0.7.0` keeps worst-case latency tighter at **18.04 ms** (`c=16`) and **50.82 ms** (`c=64`), compared to Vok's **41.98 ms** (`c=16`) and **102.01 ms** (`c=64`). At `c=1`, max latency is `6.63 ms` for `fcb 0.7.0` vs `6.91 ms` for Vok.
3. **Total server CPU per second at `c=16` and `c=64`:** At `c=64`, `fcb 0.7.0` uses **67.94 CPU-s per 10 s** (`6.79` cores) vs Vok's **78.02 CPU-s per 10 s** (`7.80` cores), and at `c=16`, `64.81` vs `65.41 CPU-s per 10 s`. Vok uses less CPU per completed page because it serves more pages in those 10 s, but consumes more total core time per second under high concurrency.
4. **Static HTML only — no JavaScript rendering, no PDF/Office:** Vok's scraper parses static HTML only. If a site requires JavaScript execution to render its DOM, use a browser-backed crawler such as [Crawl4AI](https://github.com/unclecode/crawl4ai) or [Firecrawl](https://github.com/mendableai/firecrawl). If you need local PDF or Office extraction, `fcb 0.7.0` supports them while this Vok command does not.
5. **Much broader feature set in `fcb`:** `fcb 0.7.0` ships full site `crawl`, `map`, `search`, structured `extract`, local PDF/Office parsing, optional browser rendering, and MCP tools. Vok's `examples/scrape/main.vok` is a single focused static HTML-to-Markdown endpoint.
6. **Wire transfer asymmetry (`gzip` vs plain HTML):** In this measurement, `fcb 0.7.0` sent `Accept-Encoding: gzip` on 100% of origin fetches, whereas `vok-scrape` requested plain uncompressed HTML on 100% of fetches.

Vok is one general Apache-2.0 engine in a single binary without Python, running local LLMs and 25+ multimodal model families across NVIDIA CUDA, AMD ROCm/HIP, and Apple Metal, built in its own LLVM language.

**Release status:** The current released toolchain is `vok 0.6.8`. The `examples/scrape/main.vok` server and the `contentOnly` HTML5-to-Markdown parser measured below are on the source tree (not yet shipped in `0.6.8`).

---

## Measured result

Measured on an **AMD Ryzen 9 7945HX (16 cores / 32 threads), 62 GiB RAM, Linux 6.17** with isolated CPU pinning: 4 cores / 8 threads (`8-11,24-27`) for the scrape server, 2 cores / 4 threads (`12-13,28-29`) for a Node.js gzip-honoring loopback origin (`TCP_NODELAY`, `keepAliveTimeout=60000`), and 2 cores / 4 threads (`14-15,30-31`) for a Node.js HTTP keep-alive load generator.

- **Corpus:** 248 saved `docs.firecrawl.dev` HTML pages (`0000.html`–`0247.html`, 84.7 MiB total; credit to `fcb`'s author for the corpus idea).
- **Protocol:** 5 s warm-up before timing; **5 alternating rounds** (`R1/R3/R5: vok -> fcb`, `R2/R4: fcb -> vok`), 10 s per cell, `0` errors and `0` bad responses across all 30 cells (`1,262,305` completed requests). Little's Law (`c / RPS == mean`) held within `0.03 ms` on every cell (`0` TCP loopback retransmits).
- **Rival binary:** `fcb 0.7.0` (released `2027-01-01`), run strictly as its official public release binary (SHA-256 verified, AGPL source never inspected) with `FIRECRAWL_CLOUD=off`.
- **Raw per-round data:** [`bench/comparisons/scrape.json`](https://github.com/vok-sh/vok/blob/main/bench/comparisons/scrape.json).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../images/scrape-dark.svg">
  <img alt="HTML-to-Markdown throughput on 248 docs pages (higher is better): c=1 Vok 1,635.3 vs fcb 0.7.0 919.1 pages/s (1.78x); c=16 Vok 7,208.6 vs fcb 4,273.2 (1.69x); c=64 Vok 7,096.8 vs fcb 4,360.3 (1.63x)" src="../images/scrape-light.svg">
</picture>

| Concurrency | Engine | Median pages/s | Vok / fcb | Mean (ms) | p50 (ms) | p95 (ms) | p99 (ms) | p999 (ms) | Max (ms) | Server CPU (s / 10 s) | RSS (MiB) | Total OK (5 rounds) | Errors |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `c=1` | **Vok** | **1,635.3** | **1.78×** | 0.60 | **0.49** | 1.28 | **1.80** | 4.13 | 6.91 | **8.57** | 129.3 | 80,290 | 0 |
| `c=1` | `fcb 0.7.0` | 919.1 | 1.00× | 1.08 | 0.97 | 1.87 | 2.45 | 4.66 | **6.63** | 9.15 | **112.2** | 45,202 | 0 |
| `c=16` | **Vok** | **7,208.6** | **1.69×** | 2.21 | **1.85** | 4.84 | **7.36** | 11.31 | 41.98 | 65.41 | 165.2 | 357,330 | 0 |
| `c=16` | `fcb 0.7.0` | 4,273.2 | 1.00× | 3.73 | 3.48 | 6.78 | 8.85 | 12.41 | **18.04** | **64.81** | **113.1** | 213,748 | 0 |
| `c=64` | **Vok** | **7,096.8** | **1.63×** | 9.00 | **8.43** | 16.04 | **20.75** | 35.83 | 102.01 | 78.02 | 193.8 | 349,977 | 0 |
| `c=64` | `fcb 0.7.0` | 4,360.3 | 1.00× | 14.65 | 14.42 | 21.36 | 25.25 | 37.36 | **50.82** | **67.94** | **113.6** | 215,758 | 0 |

- **Per-round throughput (5 alternating rounds, pages/s):**
  - `c=1`: Vok `[1,643.5, 1,664.8, 1,635.3, 1,494.3, 1,590.7]` vs `fcb 0.7.0` `[926.8, 922.0, 857.5, 894.6, 919.1]`
  - `c=16`: Vok `[7,455.7, 6,824.6, 7,401.8, 7,208.6, 6,830.8]` vs `fcb 0.7.0` `[4,319.3, 4,333.9, 4,269.9, 4,171.7, 4,273.2]`
  - `c=64`: Vok `[7,308.4, 7,212.5, 6,597.4, 6,740.1, 7,096.8]` vs `fcb 0.7.0` `[4,434.8, 4,360.3, 4,320.5, 4,014.1, 4,418.2]`
- **Memory (RSS):** Idle Vok `3.7 MiB` vs `fcb 0.7.0` `9.2 MiB`; under load Vok `129.3–193.8 MiB` vs `fcb 0.7.0` **112.2–113.6 MiB**; post-race Vok `110.0 MiB` vs `fcb 0.7.0` `114.8 MiB`.
- **Origin encoding:** `fcb 0.7.0` negotiated `Accept-Encoding: gzip` (`100%` compressed origin responses); `vok-scrape` fetched plain HTML (`0%` compressed origin responses).

### How Vok compares to other widely used crawlers

Only Vok and `fcb 0.7.0` were measured in the table above; the other tools below are compared on documented capabilities so you can pick the right tool:

| Tool | License | Runtime | JS pages | Local PDF / Office | Cloud fallback | Best fit |
| --- | --- | --- | --- | --- | --- | --- |
| **Vok (`examples/scrape`)** | Apache-2.0 | Single native binary | No | No | None (100% local) | High-throughput static HTML-to-Markdown & local agent servers |
| **`fcb 0.7.0`** | AGPL-3.0 | Single native binary | Optional browser | Yes | Optional (`FIRECRAWL_CLOUD=off` disables) | Lower RAM under load, tighter max latency, `crawl`/`search`/`extract`, local PDF/Office |
| **Firecrawl** | AGPL-3.0 / cloud | Node / TypeScript + Playwright | Yes | Yes | Hosted API or self-hosted | Full JS rendering, managed crawling, hosted API |
| **Crawl4AI** | Apache-2.0 | Python + Playwright | Yes | Via plugins | None (self-hosted) | Python pipelines needing headless browser rendering & LLM extraction |
| **trafilatura** | Apache-2.0 | Python | No | No | None (local library) | News/article extraction and corpus cleaning inside Python |
| **Scrapy** | BSD-3-Clause | Python | Via Playwright plugin | No | None (local framework) | Custom multi-domain spiders, pipelines, and structured item scraping |

---

## Use it yourself in three commands

From a clean Linux or macOS machine (no Python or Node required):

```sh
# 1. Install Vok (current release: 0.6.8; build examples/scrape from source until shipped in a release)
curl -fsSL https://vok.sh/install | sh

# 2. Build and start the local HTML-to-Markdown server (100% local, zero cloud fallback)
vok build --release examples/scrape/main.vok -o vok-scrape
./vok-scrape --host 127.0.0.1 --port 3002 --threads 8

# 3. Convert any static documentation page into clean Markdown
curl -s http://127.0.0.1:3002/v2/scrape \
  -H "Content-Type: application/json" \
  -d '{"url":"https://docs.firecrawl.dev/introduction"}'
```

To turn an entire static documentation site's `sitemap.xml` into local Markdown files for a coding agent:

```sh
mkdir -p ./docs-md
curl -fsSL https://docs.firecrawl.dev/sitemap.xml \
  | grep -oE 'https://docs\.firecrawl\.dev[^<]+' \
  | while read -r url; do
      slug=$(printf '%s' "$url" | sed 's|https://||; s|[^A-Za-z0-9._-]|_|g')
      curl -fsS http://127.0.0.1:3002/v2/scrape \
        -H "Content-Type: application/json" \
        -d "{\"url\":\"$url\"}" \
        | jq -r '.data.markdown // empty' > "./docs-md/${slug}.md"
    done
```

On live internet crawls, network latency and polite pacing dominate, so two local parsers finish close together. Loopback throughput matters when re-parsing cached HTML archives, serving parallel local coding agents from one machine, or processing large local corpora.

---

## Repeat the measurement

- **Expected time & cost:** ~6 minutes for 5 alternating rounds × 3 concurrencies × 2 engines (10 s per cell + 5 s warm-up); \$0 on your own Linux machine.
- **Important loopback methodology note:** Your local test origin **must honor `Accept-Encoding: gzip`** and enable `TCP_NODELAY` with HTTP keep-alive. Serving ~342 KiB uncompressed HTML over Linux loopback without gzip caused kernel TCP retransmits and multi-second RTO stalls that artificially slowed `fcb 0.7.0`. Always verify `c / RPS ≈ mean` and zero TCP retransmits (`nstat -az TcpRetransSegs`).

### 1. Fetch the 248 public docs pages

```sh
mkdir -p ./corpus
i=0
curl -fsSL https://docs.firecrawl.dev/sitemap.xml \
  | grep -oE 'https://docs\.firecrawl\.dev[^<]+' \
  | head -n 248 \
  | while read -r url; do
      printf -v name '%04d.html' "$i"
      curl -fsSL --compressed "$url" -o "./corpus/$name"
      i=$((i + 1))
    done
```

### 2. Fetch the official `fcb 0.7.0` release binary and verify SHA-256

```sh
curl -fsSLO https://github.com/kllymx/firecrawl-blood/releases/download/v0.7.0/fcb-linux-x86_64
curl -fsSLO https://github.com/kllymx/firecrawl-blood/releases/download/v0.7.0/SHA256SUMS
grep fcb-linux-x86_64 SHA256SUMS | sha256sum -c -
chmod +x fcb-linux-x86_64
```

### 3. Build Vok's scraper and start both servers on identical CPU sets

```sh
# Build Vok's scraper from this repository
vok build --release examples/scrape/main.vok -o ./vok-scrape

# Server A: Vok (pin to 4 cores / 8 threads, e.g. taskset -c 8-11,24-27)
taskset -c 8-11,24-27 ./vok-scrape --host 127.0.0.1 --port 19702 --allow-private --threads 8

# Server B: fcb 0.7.0 (same 4 cores / 8 threads, cloud fallback disabled)
FIRECRAWL_CLOUD=off taskset -c 8-11,24-27 ./fcb-linux-x86_64 serve \
  --host 127.0.0.1 --port 19703 --allow-private --allowed-host 127.0.0.1
```

Serve `./corpus/*.html` from a gzip-honoring loopback HTTP origin on separate CPUs (for example `taskset -c 12-13,28-29`, with `TCP_NODELAY` and `keepAliveTimeout = 60000`), and run an HTTP keep-alive load generator on another separate CPU set (for example `taskset -c 14-15,30-31`) posting `{"url":"http://127.0.0.1:<origin_port>/0000.html"}` ... `0247.html` to `/v2/scrape`. Warm each server for 5 s, run 10 s per concurrency (`c=1`, `c=16`, `c=64`), and alternate server order (`vok -> fcb`, `fcb -> vok`) across 5 rounds.

### Comparing other crawlers on the same saved HTML

```sh
# trafilatura (static HTML -> Markdown)
pip install trafilatura
trafilatura --markdown -i ./corpus/0000.html

# Crawl4AI (browser-backed, handles JS-rendered pages)
pip install crawl4ai && crawl4ai-setup
crwl http://127.0.0.1:18080/0000.html -o markdown
```

---

## How it works

1. **One-pass `contentOnly` HTML5 parsing ([`browser/html.vok`](https://github.com/vok-sh/vok/blob/main/browser/html.vok), [`browser/dom.vok`](https://github.com/vok-sh/vok/blob/main/browser/dom.vok)):** Makes `Document.classes` lazy so utility-heavy `class="..."` attributes are not split and interned during Markdown extraction, reuses attribute scratch buffers with SIMD quote scanning, and skips `<svg>`, `<script>`, `<style>`, and pure styling wrapper nodes in `contentOnly` mode.
2. **Docs extraction without dropping tabbed code (`browser/markdown.vok`):** Preserves standard HTML5 `inert` + `tabindex="0"` tab panels used by documentation code-language switchers while stripping closed modals and dialogs (`role="dialog"`, `aria-modal="true"`, `<div hidden data-state="closed">`).
3. **Multi-worker allocator scaling ([`runtime/memory.vok`](https://github.com/vok-sh/vok/blob/main/runtime/memory.vok)):** Scales allocator trim thresholds per worker peer and keeps `>= 4 MiB` cached blocks intact when freeing sub-grid buffers.

---

## Which GPUs, systems, and models work

Scraping runs on CPU only and needs no GPU. For the full Vok engine (from [`docs/guides/hardware.md`](./hardware.md) and [`README.md`](https://github.com/vok-sh/vok/blob/main/README.md)):

- **Systems:** Linux (x86-64 and ARM64), macOS (Apple Silicon M1–M5), Windows x64. Intel Arc and Windows on ARM are not supported yet; Alpine Linux and Intel Macs run on CPU only.
- **GPUs (for local AI serving alongside scraping):** NVIDIA CUDA (GTX 10 and newer; low-precision tensor-core paths from `sm_80` / RTX 30 onward), AMD ROCm / HIP (RX 6000, 7000, 9000, Strix Halo, Instinct), and Apple Metal. Measured by us on RTX 5090, RTX 4090, RTX PRO 6000, H100, and Strix Halo.
- **Models:** Local LLMs (`vok serve`) plus **25+ native multimodal model families** (`vok ai` for image, edit, video with sound, 3D, and voice) in one binary without Python.

---

## Limits and known faults

- **Static HTML only:** Does not execute JavaScript. Single-page apps that render documentation client-side will return empty or partial shells.
- **No PDF or Office parsing:** Local `.pdf`, `.docx`, `.xlsx`, and `.pptx` files are not parsed by this command (`fcb 0.7.0` supports them).
- **Higher RAM under load:** `129.3–193.8 MiB` RSS vs `112.2–113.6 MiB` for `fcb 0.7.0` in 8-thread mode.
- **Higher max tail latency and total CPU at `c=64`:** Max latency `102.01 ms` vs `50.82 ms` (`c=64`), `41.98 ms` vs `18.04 ms` (`c=16`); total server CPU `78.02` vs `67.94 CPU-s / 10 s` at `c=64`.
- **Plain HTML origin fetches:** `examples/scrape/main.vok` does not yet send `Accept-Encoding: gzip` to origins (`fcb 0.7.0` does).
- **Loopback vs live internet:** Over the public internet, network RTT and per-host rate limits dominate total wall time.
- **Not yet in `vok 0.6.8`:** The benchmarked server lives in `examples/scrape/main.vok` on the source tree and is not yet shipped as a built-in subcommand in `0.6.8`.

---

## Report a different result

If you get different throughput, memory, latency, or Markdown quality on your hardware or on another documentation corpus (CJK charsets, complex tables, custom docs frameworks), [open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with your CPU model, OS, exact versions, target URLs or corpus, and raw round output.
