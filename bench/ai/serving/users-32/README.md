# Qwen4-35B-A3B with 32 users on one GPU

Measured on January 1, 2027: Qwen4-35B-A3B serving 32 concurrent chats (`parallel-32x/all` in `bench/ai/endpoint`), 60-token prompts and 256-token max answers (`--no-thinking`), three rounds per engine. Every round passed all three correctness gates (`arithmetic`, `json-schema`, `niah`) with 32 of 32 lanes completing and 0 errors.

| Card | Engine | Version | Round 1 (tok/s) | Round 2 (tok/s) | Round 3 (tok/s) | Median (tok/s) | Median TTFT p50 (ms) |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| RTX 4090 (24 GB, 450 W) | Vok | `0.6.8 pre-release (e254958de2)` | 1,835.13 | 1,874.17 | 1,849.21 | **1,849** | 206 |
| RTX 4090 (24 GB, 450 W) | Seppia | `v0.8.7` | 1,638.07 | 1,619.93 | 1,609.75 | **1,620** | 201 |
| RTX 4090 (24 GB, 450 W) | llama.cpp | `b13879 (9965d267d)` | 617.57 | 609.25 | 605.47 | **609** | 4,506 |
| RTX 3090 (24 GB, 350 W) | Vok | `0.6.8 pre-release (3d27bd3752)` | 1,353.15 | 1,325.35 | 1,347.37 | **1,347** | 109 |
| RTX 3090 (24 GB, 350 W) | Seppia | `v0.8.7` | 1,263.03 | 1,261.47 | 1,261.08 | **1,261** | 228 |

## Hardware, drivers and model files

- **RTX 4090**: NVIDIA GeForce RTX 4090 (`sm_89`, 24,564 MiB VRAM, 450 W power limit), Linux CUDA, NVIDIA driver `595.112.07`. Fresh server per round in rotated engine order (`3` rounds each).
- **RTX 3090**: NVIDIA GeForce RTX 3090 (`sm_86`, 24,576 MiB VRAM, 350 W power limit), Linux CUDA, NVIDIA driver `610.57.04`. Interleaved order (Vok then Seppia, `3` rounds each), with one 32-user warmup run before each timed round.
- **Vok model**: [`vok-sh/Qwen4-35B-A3B-Vok-NV4`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4) (`33 GB` on disk; NVFP4 experts, FP8 backbone, `11,520 MB` Q4_0 n-gram table).
- **Seppia and llama.cpp model**: [`unsloth/Qwen4-35B-A3B-GGUF`](https://huggingface.co/unsloth/Qwen4-35B-A3B-GGUF) `UD-IQ4_XS` (`Qwen4-35B-A3B-UD-IQ4_XS-00001-of-00002.gguf` and `Qwen4-35B-A3B-UD-IQ4_XS-00002-of-00002.gguf`, `31 GB` total on disk).

## What this does not show

- **RTX 5090 (where Vok is behind)**: On RTX 5090 (32 GB), Basalt `v0.12.0` is faster than Vok across tested concurrencies, including 32 users. The raw round files for the public RTX 5090 comparison were not archived on disk, so no RTX 5090 row is published in `rounds.csv`.
- **Single user and smaller batches**: At 1 user, Seppia (with DFlash 2 drafting) leads Vok on both RTX 4090 and RTX 3090, and Basalt leads on RTX 5090. On RTX 4090, Seppia also led at 8 and 16 users.
- **Different quantizations and KV formats**: Each engine was run with its fastest 32-user settings that fit in 24 GB VRAM. Vok uses `Qwen4-35B-A3B-Vok-NV4` with `--kv 4` (built-in DFlash 2 drafting on RTX 4090; `--drafts 0` on RTX 3090). Seppia uses `UD-IQ4_XS` GGUF with `--quant kv=seal4 --drafter none`. llama.cpp uses `UD-IQ4_XS` GGUF with `q8_0` KV cache (`-ctk q8_0 -ctv q8_0`) and `-ot per_layer_token_embd=CPU`.
- **Short prompts**: `parallel-32x/all` sends 60-token prompts and caps each answer at 256 tokens with thinking disabled. It does not measure long-context prefill, thinking mode, or mixed prompt lengths.
- **Engines that could not run on 24 GB**: Basalt `v0.12.0` printed an error and refused to start on RTX 4090 (`sm_89`) and RTX 3090 (`sm_86`) because its build requires Blackwell (`sm_120`). vLLM `0.36.0` ran out of GPU memory during startup on both 24 GB cards.
- **RTX 3090 source revision**: the three RTX 3090 rounds ran on a work branch (`3d27bd3752`), which is not in this repository. The same change is in Vok 0.6.8 as `2411436d39`; a later run of that revision also gave 1,347 tok/s, but its raw rounds are not published here.
- **RTX 4090 vs RTX 3090 protocol**: RTX 4090 ran the full `ai/endpoint` suite on a fresh server per round with rotated order; RTX 3090 ran `parallel-32x/all` directly in interleaved rounds with one 32-user warmup before each timed round.

## Files

- [`rounds.csv`](rounds.csv): all 15 verified 32-user rounds (`card`, `engine`, `version`, `round`, `users`, `tokens_per_second`, `ttft_p50_ms`, `errors`).

## Start commands and settings

Paths below use plain model file and directory names; set `PORT` to a free local port.

**RTX 4090 — Vok (`0.6.8 pre-release`, `e254958de2`):**

```sh
VOK_OFFLINE=1 VOK_AI_GB=24 vok serve Qwen4-35B-A3B=Qwen4-35B-A3B-Vok-NV4 \
  --slots 32 --context 32768 --kv 4 --no-vision --rows 1024 \
  --device gpu:0 --port $PORT
```

**RTX 4090 — Seppia (`v0.8.7`):**

```sh
seppia serve Qwen4-35B-A3B-UD-IQ4_XS-00001-of-00002.gguf \
  --quant kv=seal4 --drafter none --ctx 32768 --no-vision --max-batch 32 \
  --port $PORT
```

**RTX 4090 — llama.cpp (`b13879`, `9965d267d`):**

```sh
llama-server -m Qwen4-35B-A3B-UD-IQ4_XS-00001-of-00002.gguf \
  --no-mmproj --load-mode mmap --lazy-mode on -ot per_layer_token_embd=CPU \
  --reasoning off -ngl 99 -fa on -kvu -np 32 -c 65536 -ctk q8_0 -ctv q8_0 \
  -ub 1024 --port $PORT
```

**RTX 3090 — Vok (`0.6.8 pre-release`, `3d27bd3752`):**

```sh
vok serve Qwen4-35B-A3B=Qwen4-35B-A3B-Vok-NV4 \
  --slots 32 --context 32768 --kv 4 --no-vision --rows 512 \
  --device gpu:0 --port $PORT --drafts 0
```

**RTX 3090 — Seppia (`v0.8.7`):**

```sh
seppia serve Qwen4-35B-A3B-UD-IQ4_XS-00001-of-00002.gguf \
  --quant kv=seal4 --drafter none --ctx 32768 --no-vision --max-batch 32 \
  --port $PORT
```

## Run it again

Start one server above, then run the 32-user benchmark from the repository root (`bench/ai/serving` also automates multi-engine serving runs via `suite.vok`):

```sh
vok bench run ai/endpoint parallel-32x/all --out round1.json \
  --url http://localhost:$PORT --suite full --concs 32 --no-thinking
```

Repeat for three rounds, restarting the server and rotating engine order between rounds.
