# Muse-Glimmer-1.5-30B with 64, 128, and 256 users on one RTX 5090

Measured on January 2, 2027 on one NVIDIA GeForce RTX 5090 (32 GB VRAM, `sm_120`, Linux): `Muse-Glimmer-1.5-30B` (NVFP4 4-bit), 256 coding prompts, `temperature = 0`, `max_tokens = 420`, `4096` context, no drafter, prefix cache at each engine's default.

**Result:** **vLLM nightly (`0.36.0rc1.dev1284`, BF16 KV, `humming` NVFP4 linear backend) wins at every tested concurrency (64, 128, and 256 users)** with 0 errors and the lowest median time-to-first-token (TTFT p50).

## Summary (`all.jsonl` / `rounds.csv`)

Three rounds per engine, one fresh server each round, the order of the engines turned by one each round.

| Engine | Users | Round 1 | Round 2 | Round 3 | Median tok/s | TTFT p50, median (s) | Completed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| vLLM nightly (BF16 KV) | 64 | 2,379.7 | 2,353.6 | 2,298.2 | **2,353.6** | 2.56 | 64/64 |
| vLLM nightly (BF16 KV) | 128 | 2,998.6 | 2,927.4 | 2,855.5 | **2,927.4** | 5.28 | 128/128 |
| vLLM nightly (BF16 KV) | 256 | 3,414.5 | 3,265.4 | 3,258.5 | **3,265.4** | 10.87 | 256/256 |
| Vok 0.6.8 (8-bit KV) | 64 | 2,127.6 | 2,225.3 | 2,156.1 | **2,156.1** | 2.83 | 64/64 |
| Vok 0.6.8 (8-bit KV) | 128 | 2,679.2 | 2,807.8 | 2,662.9 | **2,679.2** | 5.49 | 128/128 |
| Vok 0.6.8 (8-bit KV) | 256 | 2,925.2 | 3,044.4 | 3,169.2 | **3,044.4** | 10.64 | 256/256 |
| Vok 0.6.8 (4-bit KV) | 64 | 2,055.1 | 2,099.8 | 2,128.2 | **2,099.8** | 2.64 | 64/64 |
| Vok 0.6.8 (4-bit KV) | 128 | 2,519.0 | 2,605.4 | 2,674.3 | **2,605.4** | 5.32 | 128/128 |
| Vok 0.6.8 (4-bit KV) | 256 | 2,793.2 | 2,931.1 | 2,891.8 | **2,891.8** | 10.87 | 256/256 |
| Basalt 0.12.0 (`--max-running 64 --spec 0`) | 64 | 1,970.6 | 1,935.5 | 1,910.8 | **1,935.5** | 7.02 | 64/64 |
| Basalt 0.12.0 (`--max-running 64 --spec 0`) | 128 | 1,124.0 | 1,081.3 | 966.3 | **1,081.3** | 16.36 | 128/128 |
| Basalt 0.12.0 (`--max-running 64 --spec 0`) | 256 | 489.7 | 479.6 | 505.3 | **489.7** | 56.26 | 256/256 |
| Seppia (`auto`) | 64 | 722.4 | 725.2 | 714.1 | **722.4** | 19.68 | 64/64 |
| Seppia (`auto`) | 128 | 708.6 | 695.5 | 694.9 | **695.5** | 22.98 | 96/128 (HTTP 503) |
| Seppia (`auto`) | 256 | 646.2 | 650.6 | 660.1 | **650.6** | 27.01 | 96/256 (HTTP 503) |

- **vLLM `--kv-cache-dtype fp8` (`vllm-fp8.cmd`):** failed on startup on a clean Ubuntu image without the CUDA toolkit (`RuntimeError: Could not find nvcc and default cuda_home='/usr/local/cuda' doesn't exist`; DeepGEMM and FlashInfer FP8 JIT require `nvcc`, alongside `gcc` and `python3-dev`).

## Files

- [`conditions.json`](conditions.json): workload metadata and exact engine labels.
- [`all.jsonl`](all.jsonl) and [`rounds.csv`](rounds.csv): all 45 round summaries.
- [`vllm-bf16.cmd`](vllm-bf16.cmd), [`vllm-fp8.cmd`](vllm-fp8.cmd), [`vok.cmd`](vok.cmd), [`vok-fast.cmd`](vok-fast.cmd), [`basalt-spec0.cmd`](basalt-spec0.cmd), [`seppia-auto.cmd`](seppia-auto.cmd): exact server launch commands.

## The workload

All requests start at the same moment against `/v1/chat/completions`, streamed, after a warm-up of 32 short requests. Total tok/s is all output tokens divided by the time from the start until the last request ends. Each request is one user message:

```text
Write a complete {language} implementation of {module} (module #{i} r{round}) with inline unit tests. Output clean code only, no markdown fences.
```

with `temperature` 0, `max_tokens` 420 and thinking off (`chat_template_kwargs`: `enable_thinking` false). Request `i` (from 1) uses language `(i-1) mod 16` and module `(i-1) / 16 mod 16` of these lists, so that the 256 prompts differ:

- Languages: Rust, Go, TypeScript, C++, Zig, Python, Java, C#, Swift, Kotlin, Elixir, OCaml, SQL, Bash, GLSL, Ruby
- Modules: ring_buffer, lru_cache, bloom_filter, merkle_tree, radix_sort, bplus_tree, skip_list, trie_index, http_parser, json_lexer, base64_codec, crc32_hash, raft_log, rate_limiter, cron_parser, jwt_verify
