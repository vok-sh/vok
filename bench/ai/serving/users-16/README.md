# Qwen4-35B-A3B with 16 users and long prompts on one RTX 5090

Measured on January 2, 2027 on one NVIDIA GeForce RTX 5090 (32,607 MiB VRAM, 575 W power limit, driver `595.99.02`, Linux): `Qwen4-35B-A3B` (4-bit), 16 distinct ~1,403-token technical prompts (range 1,327–1,488 tokens), `max_tokens = 300`, `temperature = 0`, `32,768` context, default OpenAI `/v1/chat/completions` streaming mode with `include_usage = true`.

**Result:** **Vok `0.6.9` (`69a20a7572`, identical `ai/llm/` to `0.6.9` tag `1ad7ec7ce7`) leads vLLM nightly, Basalt `0.12.0`, and `llama.cpp` `b13879` at both 16 concurrent users and 1 user** with 0 errors and 0 degenerate outputs across every round.

## Protocol

- **Paired 3-round interleaved comparisons:** for each rival, three rounds alternated server order (`R1: Rival -> Vok`, `R2: Vok -> Rival`, `R3: Rival -> Vok`) with a **fresh server process every round**.
- **Warm-up and measurement:** each fresh server ran a 1-user and 16-user warm-up followed by one timed 16-user burst (all 16 requests launched simultaneously from one client) and one timed 1-user request. Total throughput is `sum(completion_tokens) / wall_s`.
- **Uncached prompts:** every round prepended a unique byte-0 nonce so prefix caches could not reuse previous rounds (`0` cached prompt tokens verified on Vok, vLLM, and Basalt; `llama.cpp` caches only the 13-token chat-template header `<|im_start|>user\n`). Vok's on-disk KV cache was cleared before every server start.
- **Engine tuning:** before each head-to-head, we probed alternative configurations for each rival and raced the fastest 16-user setting.

## Paired Head-to-Head Summary (`rounds.csv`)

| Pair & Engine | Users | Round 1 | Round 2 | Round 3 | Median tok/s | Vok Ratio | TTFT p50, med (ms) | TTFT p95, med (ms) | Errors / Insane |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Pair 1: Vok `0.6.9` | 16 | 1,503.0 | 1,657.6 | 1,718.7 | **1,657.6** | **1.57x (+56.6%)** | **548.9** | **902.2** | 0 / 0 |
| Pair 1: vLLM nightly (`0.36.0rc1.dev1284`, BF16 KV, `humming`) | 16 | 1,058.8 | 1,087.9 | 900.0 | 1,058.8 | baseline | 742.2 | 1,230.9 | 0 / 0 |
| Pair 1: Vok `0.6.9` | 1 | 519.0 | 557.9 | 579.3 | **557.9** | **3.48x (+248%)** | **56.7** | **56.7** | 0 / 0 |
| Pair 1: vLLM nightly (`0.36.0rc1.dev1284`, BF16 KV, `humming`) | 1 | 160.2 | 160.4 | 160.3 | 160.3 | baseline | 72.9 | 72.9 | 0 / 0 |
| Pair 2: Vok `0.6.9` | 16 | 1,565.3 | 1,709.1 | 1,611.6 | **1,611.6** | **1.29x (+28.7%)** | **558.3** | **893.0** | 0 / 0 |
| Pair 2: Basalt `0.12.0` (`--max-running 16 --kv int8`) | 16 | 1,251.8 | 1,239.6 | 1,310.9 | 1,251.8 | baseline | 1,261.2 | 2,481.8 | 0 / 0 |
| Pair 2: Vok `0.6.9` | 1 | 564.3 | 550.0 | 559.9 | **559.9** | **1.11x (+10.9%)** | **63.5** | **63.5** | 0 / 0 |
| Pair 2: Basalt `0.12.0` (`--max-running 16 --kv int8`) | 1 | 503.4 | 504.7 | 593.3 | 504.7 | baseline | 104.8 | 104.8 | 0 / 0 |
| Pair 3: Vok `0.6.9` | 16 | 1,470.4 | 1,460.9 | 1,643.6 | **1,470.4** | **2.44x (+144%)** | **570.9** | **949.9** | 0 / 0 |
| Pair 3: `llama.cpp` `b13879` (`UD-IQ4_XS`) | 16 | 613.6 | 593.9 | 602.8 | 602.8 | baseline | 2,757.8 | 3,775.7 | 0 / 0 |
| Pair 3: Vok `0.6.9` | 1 | 529.2 | 539.8 | 499.5 | **529.2** | **3.60x (+261%)** | **63.8** | **63.8** | 0 / 0 |
| Pair 3: `llama.cpp` `b13879` (`UD-IQ4_XS`) | 1 | 148.1 | 146.8 | 146.3 | 146.8 | baseline | 706.9 | 706.9 | 0 / 0 |
| *Overall Vok `0.6.9` (all 9 rounds)* | 16 / 1 | — | — | — | **1,611.6 / 550.0** | — | **559.8 / 63.5** | **902.2 / 63.5** | 0 / 0 |

## Tuning Probes (`probes.csv`)

Single-round configuration probes run before selecting each rival's head-to-head command:

| Engine & Config | 16 users (tok/s · TTFT p50) | 1 user (tok/s · TTFT p50) | Selected? |
| --- | ---: | ---: | --- |
| vLLM nightly: BF16 KV + `humming` (`--max-num-seqs 256`) | **1,089.9** (675.5 ms) | 160.8 (74.1 ms) | Yes |
| vLLM nightly: FP8 KV + `humming` (`--kv-cache-dtype fp8`) | 1,023.9 (957.8 ms) | 155.9 (124.9 ms) | No |
| vLLM nightly: BF16 KV + MTP3 (`--max-num-seqs 64`) | 804.5 (2,453.6 ms) | **253.2** (82.0 ms) | No (Vok 1u `557.9` is still 2.20x faster) |
| vLLM nightly: BF16 KV + MTP5 (`--max-num-seqs 64`) | 645.9 (2,852.3 ms) | 242.3 (72.5 ms) | No |
| Basalt `0.12.0`: `--max-running 16 --kv int8` (default `verify-window=8`) | **1,291.7** (1,247.1 ms) | **569.5** (106.7 ms) | Yes |
| Basalt `0.12.0`: `--max-running 32 --kv int8` (default `verify-window=8`) | 1,272.8 (1,299.1 ms) | 524.4 (100.7 ms) | No |
| Basalt `0.12.0`: `--max-running 16 --kv int8 --spec 0` | 828.6 (1,214.7 ms) | 284.0 (91.7 ms) | No |
| `llama.cpp` `b13879`: plain (`-np 16 -c 524288 -ctk q8_0 -ctv q8_0 -ub 1024`) | **566.7** (3,184.9 ms) | **145.2** (715.6 ms) | Yes |
| `llama.cpp` `b13879`: `--spec-type draft-dflash` | 421.1 (3,960.9 ms) | 103.8 (1,594.2 ms) | No |

## Versions, Weights, and Files

- **Vok `0.6.9`** (`69a20a7572`, unchanged in `0.6.9` `1ad7ec7ce7` across `ai/llm/`): [`vok-sh/Qwen4-35B-A3B-Vok-NV4`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4) (33 GiB). Warm-cache ready in 24–26 s. Command: [`vok.cmd`](vok.cmd).
- **vLLM nightly `0.36.0rc1.dev1284+g6206511c1`** (`humming-kernels 0.1.22`, `flashinfer-python 0.7.8.post1`): `nvidia/Qwen4-35B-A3B-NVFP4` (44 GiB). Ready in 78–81 s (`30,012 MiB` VRAM, `157,882` KV tokens). Command: [`vllm-bf16.cmd`](vllm-bf16.cmd).
- **Basalt `0.12.0`** (`09a63c2896`): `jesdga/Qwen4-35B-A3B-Basalt` (`Qwen4-35B-A3B-NVFP4.basalt`, 33 GiB). Lazy load 10.7 s (`cuda0=19.1 GiB`, `ram=11.8 GiB`, `kv 0.1/6.8 GiB`). Command: [`basalt-mr16.cmd`](basalt-mr16.cmd).
- **`llama.cpp` `1.3.0-dev` (`b13879`, `9965d267d`, CUDA 13.5)**: [`unsloth/Qwen4-35B-A3B-GGUF`](https://huggingface.co/unsloth/Qwen4-35B-A3B-GGUF) (`UD-IQ4_XS`, 31 GiB). Ready in 6–7 s (`28,540 MiB` VRAM). Command: [`llama-cpp.cmd`](llama-cpp.cmd).

Data files: [`conditions.json`](conditions.json), [`rounds.csv`](rounds.csv), [`probes.csv`](probes.csv), [`all.jsonl`](all.jsonl).
