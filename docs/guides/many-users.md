---
description: "Serve 32 to 256 users or agents from one RTX 3090, 4090 or 5090 with Vok, vLLM or Basalt: measured results, commands and which engine to choose."
---
# Many Users or Agents at Once on One GPU

Vok is one general engine — a single program file with no Python runtime — for running many models (text, pictures, video, and voice) across many GPUs, built on its own compiler and GPU code. This page documents our 64, 128, and 256 concurrent user measurements on one RTX 5090: on `Muse-Glimmer-1.5-30B` **vLLM wins at every concurrency**, on `Qwen4-35B-A3B` **Vok wins at every concurrency**, alongside our 32-user measurements on 24 GB GPUs, exact commands for every engine, what vLLM needs on a clean Ubuntu machine, and when to choose vLLM versus Vok.

For single-user latency and model-specific setup, see [Muse-Glimmer-1.5-30B on One GPU](muse-glimmer.md) and [Local AI on a 32 GB GPU](local-ai-32gb.md).

---

## 1. Who wrote this and where others win

This guide is written and measured by the Vok team. On a single 32 GB RTX 5090 at high concurrency, **vLLM is faster than Vok on Muse-Glimmer, and Vok is faster on Qwen4-35B-A3B** ([table](#qwen4-35b-a3b-on-one-rtx-5090)):

- **vLLM nightly (`0.36.0rc1.dev1284`, BF16 KV, `humming` NVFP4 linear backend) wins at 64, 128, and 256 concurrent users on RTX 5090 (`Muse-Glimmer-1.5-30B`, 2027-01-02).** Medians of three rounds: **2,354 tok/s** at 64 users, **2,927 tok/s** at 128 and **3,265 tok/s** at 256, which is 7% to 9% more than Vok 0.6.8 (8-bit KV: 2,156, 2,679 and 3,044), with 0 errors on both sides.
- **Basalt 0.12.0 leads at low concurrency on RTX 5090.** On `Qwen4-35B-A3B` (2026-12-31, 3-run medians), Basalt leads at 1 user (693 vs 588 tok/s) and 4 users (1,198 vs 993 tok/s); at 8 users they are tied (1,681 vs 1,677 tok/s). On 2027-01-01 (`parallel-32x/all`), Basalt 0.12.0 was level with Vok at 32 users on RTX 5090 (3,423 vs 3,416 tok/s). On `Muse-Glimmer-1.5-30B` (2026-12-31), Basalt also leads at 1 user (271–664 vs 218–598 tok/s) and 4 users (746 vs 631 tok/s).
- **Seppia 0.8.7 leads at 1 user on RTX 4090 and RTX 3090**, and also led at 8–16 users on RTX 4090 in our 24 GB runs.

### When to choose vLLM, and when Vok still makes sense

- **Choose vLLM** when you run Linux on a 32 GB+ NVIDIA GPU, serve 64 to 256+ concurrent users of a model such as Muse-Glimmer, and want the highest throughput and lowest first-token latency.
- **Choose Vok** when you want:
  - **One program file with no Python runtime** (`curl | sh`, no venv, no `gcc`, no `python3-dev`, no `nvcc` CUDA toolkit).
  - **Fast 1-command startup:** 11 seconds ready for `Muse-Glimmer-1.5-30B` on RTX 5090 vs 46.4 seconds for vLLM.
  - **24 GB GPUs at 32 concurrent users:** on RTX 4090 and RTX 3090, `vLLM 0.36.0` ran out of VRAM on startup on `Qwen4-35B-A3B` and `Basalt 0.12.0` refused to start (`sm_120` only), while Vok served 32 users at 1,849 tok/s (4090) and 1,347 tok/s (3090).
  - **Broader platforms and modalities in one binary:** Windows, macOS (Apple Metal), and AMD ROCm/HIP GPUs, plus text, pictures, video, and voice models — see [Hardware Support](hardware.md).

---

## 2. The result in one table and one chart

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../images/many-users-dark.svg">
  <img alt="Muse-Glimmer-1.5-30B on one RTX 5090: 64, 128, and 256 concurrent users. vLLM nightly (BF16 KV) wins at 64 (2,354), 128 (2,927), and 256 (3,265) tok/s ahead of Vok 0.6.8, Basalt 0.12.0, and Seppia." src="../images/many-users-light.svg" width="880">
</picture>

### 64, 128, and 256 concurrent users on one RTX 5090 (`Muse-Glimmer-1.5-30B`, NVFP4 4-bit, 2027-01-02)

256 coding prompts, `temperature = 0`, `max_tokens = 420`, `4096` context, no drafter. Raw summaries and `.cmd` files are archived in [`bench/ai/serving/users-256/`](https://github.com/vok-sh/vok/tree/main/bench/ai/serving/users-256). Medians of three rounds.

| Engine | 64 users (tok/s · TTFT p50) | 128 users (tok/s · TTFT p50) | 256 users (tok/s · TTFT p50) | Errors / Status |
| --- | --- | --- | --- | --- |
| **vLLM nightly `0.36.0rc1.dev1284` (BF16 KV)** | **2,354** (2.56 s) | **2,927** (5.28 s) | **3,265** (10.87 s) | 0 errors |
| **Vok `0.6.8` (8-bit KV)** | 2,156 (2.83 s) | 2,679 (5.49 s) | 3,044 (10.64 s) | 0 errors |
| **Vok `0.6.8` (4-bit KV)** | 2,100 (2.64 s) | 2,605 (5.32 s) | 2,892 (10.87 s) | 0 errors |
| **Basalt `0.12.0` (`--max-running 64 --spec 0`)** | 1,936 (7.02 s) | 1,081 (16.36 s) | 490 (56.26 s) | 0 errors (queued above 64 slots) |
| **Seppia (`auto`)** | 722 (19.68 s) | 696 (22.98 s) | 651 (27.01 s) | 0 errors at 64; answers 96 of 128 and 96 of 256 (HTTP 503) |
| **vLLM nightly (`--kv-cache-dtype fp8`)** | Failed on startup | Failed on startup | Failed on startup | Needs `nvcc` (`CUDA_HOME=/usr/local/cuda`) |


### Qwen4-35B-A3B on one RTX 5090

64, 128, and 256 coding prompts at once, NVFP4 4-bit, 2027-01-02, `temperature = 0`, `max_tokens = 420`, `4096` context, no drafter. Medians of three rounds, 0 errors on both sides. Every round and the three commands are in [`bench/ai/serving/users-256/qwen4/`](https://github.com/vok-sh/vok/tree/main/bench/ai/serving/users-256/qwen4).

| Engine | 64 users (tok/s · TTFT p50) | 128 users (tok/s · TTFT p50) | 256 users (tok/s · TTFT p50) |
| --- | --- | --- | --- |
| **Vok `0.6.8` (8-bit KV)** | **2,747** (2.52 s) | **3,078** (5.49 s) | 3,058 (11.24 s) |
| **Vok `0.6.8` (4-bit KV)** | 2,679 (3.00 s) | 3,059 (6.00 s) | **3,099** (12.05 s) |
| **vLLM nightly `0.36.0rc1.dev1284` (BF16 KV, text only, prefix cache)** | 1,994 (2.34 s) | 1,978 (10.72 s) | 2,073 (27.84 s) |

**Why the order changes.** Qwen4-35B-A3B keeps a recurrent state for each chat beside its KV cache. vLLM pads its cache blocks to 1,088 tokens for this model, so only 38 of these short chats fit in 32 GB at the same time, and the others wait. Vok had all 128 writing at once. At 64 users vLLM gives its median first word slightly sooner.

We tried four vLLM settings at 64 and 128 users (prefix cache on and off, BF16 and FP8 KV, a larger token batch) and raced the fastest. vLLM ran with `--max-num-seqs 150`, which its memory never reached. A GPU with more memory, or a later vLLM, can change this result.

### 32 concurrent users across RTX 5090, RTX 4090, and RTX 3090 (`Qwen4-35B-A3B`, 4-bit, 3-round medians, 0 errors)

| GPU (VRAM) | Date | Vok (total tok/s / TTFT p50) | Basalt 0.12.0 | Seppia 0.8.7 | llama.cpp | vLLM 0.36.0 |
| --- | --- | --- | --- | --- | --- | --- |
| **RTX 5090** (32 GB) | 2026-12-31 | **3,582** (`0.6.7`, 8-bit KV) | 3,408 | 2,183 | 1,176 (`b13852`) | — |
| **RTX 5090** (32 GB) | 2027-01-01 | 3,416 (`0.6.8` pre-rel, `parallel-32x/all`) | **3,423** | — | — | — |
| **RTX 4090** (24 GB) | 2027-01-01 | **1,849** / 206 ms (`0.6.8` pre-rel, 4-bit KV) | Unsupported (`sm_120` only) | 1,620 / 201 ms | 609 / 4,506 ms (`b13879`) | OOM on startup |
| **RTX 3090** (24 GB) | 2027-01-01 | **1,347** / 109 ms (`0.6.8` pre-rel, 4-bit KV) | Unsupported (`sm_120` only) | 1,261 / 228 ms | 514 (`b13879`) | OOM on startup |

*RTX 4090 (all three engines) and RTX 3090 (Vok and Seppia) numbers are 3-round medians from the 15 archived rounds in [`bench/ai/serving/users-32/rounds.csv`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/users-32/rounds.csv). The 2027-01-01 RTX 5090 row (`3,416` vs `3,423`) and RTX 3090 `llama.cpp` `514` are from the same 2027-01-01 comparison reported in [`README.md`](https://github.com/vok-sh/vok/blob/main/README.md) (not archived in `rounds.csv`). The 2026-12-31 RTX 5090 row is from the scaling run (`Vok 0.6.7`, `413efdfd87`).*

### Choosing slots, context, and KV precision

| GPU | Target concurrency | Suggested Vok flags | Why |
| --- | --- | --- | --- |
| **RTX 3090 (24 GB)** | 16–32 users | `--slots 32 --context 32768 --kv 4 --no-vision --rows 512 --drafts 0` | 4-bit KV + `--no-vision` fits 32 slots in 24 GB; `--rows 512` caps prefill scratchpad; `--drafts 0` avoids draft overhead. |
| **RTX 4090 (24 GB)** | 16–32 users | `--slots 32 --context 32768 --kv 4 --no-vision --rows 1024` | Higher compute lets `--rows 1024` prefill faster while 4-bit KV fits 32 slots cleanly in 24 GB. |
| **RTX 5090 (32 GB)** | 32 users | `--slots 32 --context 32768 --kv 8 --no-vision` | 32 GB holds 8-bit KV comfortably (`--no-vision` applies to Qwen4; on text-only Muse-Glimmer with `--rows 1024 --draft block --drafts 127`, the shared 8-bit KV pool held `455,200` tokens at 28.3 GiB peak VRAM). |
| **RTX 5090 (32 GB)** | 64–256 users | `--slots 256 --context 4096 --kv 8 --fuse nv --drafts 0 --no-vision` | 8-bit KV is slightly faster than 4-bit KV at 4K context (`3,044` vs `2,892` tok/s at 256 users); drop to `--kv 4` for longer contexts. If you only need Linux + NVIDIA, vLLM is faster here. |

**Does 4-bit KV hurt long-context accuracy?** On `Qwen4-35B-A3B` across 1,199 long-context questions at 8K, 16K, and 28K tokens (RTX 5090, Vok `e254958de2`, [`bench/ai/serving/kv-quality/README.md`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/kv-quality/README.md)): `--kv 16` scored **82.4%**, `--kv 8` scored **81.5%**, and `--kv 4` scored **82.7%** (4-bit minus 16-bit: `+0.3` percentage points, 95% CI `-1.3` to `+1.9`, McNemar `p = 0.76`), while greedy next-token choice shifted on ~7% of positions.

---

## 3. Use it yourself in three commands from a clean machine

### Vok (single binary, no Python required)

```bash
# 1. Install Vok with the AI profile
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
export PATH="$HOME/.vok/bin:$PATH"   # or open a new terminal

# 2. Check detected GPUs and start the server (256-slot RTX 5090 example)
vok doctor
vok llm devices
vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok \
  --device gpu:0 --port 8000 --slots 256 --context 4096 --drafts 0 --kv 8 --fuse nv --no-vision

# 3. Send a test request (run in a second terminal)
curl -s http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Muse-Glimmer-1.5-30B-Vok","messages":[{"role":"user","content":"List three prime numbers."}],"max_tokens":64}'
```

To test the exact same flow on a laptop or CPU-only machine without a big GPU, swap in the 0.8B starter model:

```bash
vok serve qwen3.5-0.8b --cpu --slots 4 --context 4096 --port 8000
```

### What vLLM needs on a clean Ubuntu machine

If you choose vLLM for maximum 64–256 user throughput on a Linux NVIDIA server, a clean Ubuntu image needs system build tools in addition to Python and the vLLM package:

- **`gcc` and `python3-dev`** (`sudo apt-get install -y gcc python3-dev`) for Triton and C/C++ runtime extensions.
- **CUDA toolkit (`nvcc` at `/usr/local/cuda` or `CUDA_HOME`)** if you enable `--kv-cache-dtype fp8` or DeepGEMM. Without `nvcc`, `--kv-cache-dtype fp8` failed on startup in our test with `RuntimeError: Could not find nvcc and default cuda_home='/usr/local/cuda' doesn't exist`.
- **BF16 KV works without `nvcc`** (leaving 11.02 GiB of KV cache on a 32 GB RTX 5090 with `--gpu-memory-utilization 0.92`, 46.4 s cold worker startup) and still beat Vok at 64, 128, and 256 users.

---

## 4. Repeat the measurement

### Exact commands of every engine (64 / 128 / 256 users, RTX 5090, `Muse-Glimmer-1.5-30B` NVFP4)

Raw `.cmd` files and round summaries are committed in [`bench/ai/serving/users-256/`](https://github.com/vok-sh/vok/tree/main/bench/ai/serving/users-256).

**vLLM nightly `0.36.0rc1.dev1284` (BF16 KV — winner, [`vllm-bf16.cmd`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/users-256/vllm-bf16.cmd)):**
```bash
vllm serve <path-to-muse-nv4> --host 127.0.0.1 --port 8000 \
  --max-model-len 4096 --max-num-seqs 256 --gpu-memory-utilization 0.92 \
  --kernel-config '{"linear_backend_per_quant":{"nvfp4_w4a16":"humming"}}'
```

**vLLM nightly (FP8 KV — failed without `nvcc`, [`vllm-fp8.cmd`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/users-256/vllm-fp8.cmd)):**
```bash
vllm serve <path-to-muse-nv4> --host 127.0.0.1 --port 8000 \
  --max-model-len 4096 --max-num-seqs 256 --gpu-memory-utilization 0.92 \
  --kernel-config '{"linear_backend_per_quant":{"nvfp4_w4a16":"humming"}}' \
  --kv-cache-dtype fp8
```

**Vok `0.6.8` (8-bit KV, [`vok.cmd`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/users-256/vok.cmd)):**
```bash
vok llm serve vok-sh/Muse-Glimmer-1.5-30B-Vok \
  --device gpu:0 --port 8000 --slots 256 --context 4096 --drafts 0 --kv 8 --fuse nv --no-vision
```

**Vok `0.6.8` (4-bit KV, [`vok-fast.cmd`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/users-256/vok-fast.cmd)):**
```bash
vok llm serve vok-sh/Muse-Glimmer-1.5-30B-Vok \
  --device gpu:0 --port 8000 --slots 256 --context 4096 --drafts 0 --kv 4 --fuse nv --no-vision
```

**Basalt `v0.12.0` ([`basalt-spec0.cmd`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/users-256/basalt-spec0.cmd)):**
```bash
basalt serve Muse-Glimmer-1.5-30B-NVFP4.basalt --host 127.0.0.1 --port 8000 \
  --max-running 64 --max-context 4096 --kv int8 --spec 0
```

**Seppia (`auto`, [`seppia-auto.cmd`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/users-256/seppia-auto.cmd)):**
```bash
seppia serve <path-to-muse-nv4> --no-vision --host 127.0.0.1 --port 8000
```

### Exact commands for the 24 GB 32-user runs (`Qwen4-35B-A3B`, 2027-01-01)

- **Vok (RTX 4090, `0.6.8` pre-release `e254958de2`, [`vok-sh/Qwen4-35B-A3B-Vok-NV4`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4)):**
  ```bash
  VOK_OFFLINE=1 VOK_AI_GB=24 vok serve Qwen4-35B-A3B=Qwen4-35B-A3B-Vok-NV4 \
    --slots 32 --context 32768 --kv 4 --no-vision --rows 1024 --device gpu:0 --port 8000
  ```
- **Vok (RTX 3090, `0.6.8` pre-release `3d27bd3752`, in `0.6.8` as `2411436d39`):**
  ```bash
  vok serve Qwen4-35B-A3B=Qwen4-35B-A3B-Vok-NV4 \
    --slots 32 --context 32768 --kv 4 --no-vision --rows 512 --device gpu:0 --port 8000 --drafts 0
  ```
- **Seppia `v0.8.7` ([`unsloth/Qwen4-35B-A3B-GGUF`](https://huggingface.co/unsloth/Qwen4-35B-A3B-GGUF) `UD-IQ4_XS`):**
  ```bash
  seppia serve Qwen4-35B-A3B-UD-IQ4_XS-00001-of-00002.gguf \
    --quant kv=seal4 --drafter none --ctx 32768 --no-vision --max-batch 32 --port 8000
  ```
- **llama.cpp `b13879` (`9965d267d`, RTX 4090):**
  ```bash
  llama-server -m Qwen4-35B-A3B-UD-IQ4_XS-00001-of-00002.gguf \
    --no-mmproj --load-mode mmap --lazy-mode on -ot per_layer_token_embd=CPU \
    --reasoning off -ngl 99 -fa on -kvu -np 32 -c 65536 -ctk q8_0 -ctv q8_0 \
    -ub 1024 --port 8000
  ```

### Prompts, raw files, time, cost, and variance

- **64/128/256-user workload:** 256 coding prompts (~180 prompt tokens each), `temperature = 0`, `max_tokens = 420`, `4096` context, no drafter. Raw summaries and `.cmd` files: [`bench/ai/serving/users-256/`](https://github.com/vok-sh/vok/tree/main/bench/ai/serving/users-256).
- **32-user 24 GB workload:** `parallel-32x/all` (60-token prompts, 256-token max, `--no-thinking`, 3 rounds, 3 correctness gates). Raw CSV and README: [`bench/ai/serving/users-32/`](https://github.com/vok-sh/vok/tree/main/bench/ai/serving/users-32).
- **KV quality workload:** 1,199 long-context questions at 8K/16K/28K tokens: [`bench/ai/serving/kv-quality/README.md`](https://github.com/vok-sh/vok/blob/main/bench/ai/serving/kv-quality/README.md).
- **Time and cost to repeat:** Downloading a 4-bit 30B–35B model (~18–22 GB) takes 3–8 minutes on a 1 Gbps link; running 64/128/256 concurrent rounds takes ~2 minutes per engine per round (~10 minutes total for 3 rounds of vLLM + Vok). On an on-demand cloud RTX 5090 (~$0.80–$1.50/hr) or RTX 4090 (~$0.40–$0.70/hr), a full repeat costs under $2.
- **Observed variance:** Across three rounds at 256 users on RTX 5090, vLLM ranged from 3,258 to 3,414 tok/s and Vok (8-bit KV) from 2,925 to 3,169; no Vok round reached the slowest vLLM round. On 24 GB cards (`users-32/rounds.csv`), 3-round spread was 0.2%–2.1%. Treat differences under 3–5% as noise.

---

## 5. Why it is fast (and why vLLM is faster at 64–256 users)

When 32 to 256 users generate tokens together on one GPU, throughput depends on packing active rows into batched matrix multiplies and fitting everyone's KV cache into VRAM:

- **Paged quantized KV pool with a lossless ring** ([`ai/llm/kv.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/kv.vok), [`ai/llm/kvformat.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/kvformat.vok)): Vok allocates small pages on demand from one shared pool (`1,048,576` positions in 4-bit KV on RTX 5090) and keeps the initial sink tokens and recent tokens in F16. That lets 32 slots of a 35B MoE fit inside 24 GB without losing long-context accuracy (`82.7%` at 4-bit vs `82.4%` at 16-bit).
- **Fused 4-bit/8-bit copy-engine GEMM and batched MoE launches** ([`ai/llm/gemm_nv.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/gemm_nv.vok), [`ai/llm/gemm_tile.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/gemm_tile.vok)): Packing active rows into one tiled matrix multiply per layer amortizes VRAM weight reads across all active slots.
- **Continuous batching and prefix sharing** ([`ai/llm/engine.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/engine.vok), [`ai/llm/generate.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/generate.vok), [`ai/llm/block.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/block.vok)): Finished requests leave immediately while new ones join on the next step, and shared system prompts reuse KV pages.
- **Why vLLM still beats Vok by 7–9% at 64–256 users on RTX 5090:** vLLM's `humming` NVFP4 linear backend, CUDA-graph decode capture (`0.54 GiB` graph pool), and mature chunked-prefill / FlashInfer attention scheduling keep the RTX 5090 closer to peak tensor-core utilization during 64–256-slot bursts.

---

## 6. Which GPUs, systems and models work

From [Hardware Support](hardware.md) and the released model catalog ([`ai/llm/models/entries.vok`](https://github.com/vok-sh/vok/blob/main/ai/llm/models/entries.vok)):

- **GPUs and systems:**
  - **NVIDIA CUDA (`sm_80+`):** RTX 3090, RTX 4090, RTX 5090, A100, L40S, H100, H200, B200 on Linux and Windows.
  - **AMD ROCm / HIP:** RDNA 3/4 and CDNA 2/3 GPUs on Linux.
  - **Apple Silicon (Metal):** M1–M4 unified memory on macOS.
  - **CPU:** x86-64 and ARM64 Linux/macOS for small models and testing.
  - **Not yet supported:** Intel Arc GPUs and Windows on ARM.
- **Released models suited for multi-user serving:**
  - **30B–35B MoE (24–32 GB GPUs):** `qwen4-35b-a3b`, `muse-glimmer-1.5-30b`.
  - **95B MoE (32 GB GPU + 64 GB RAM):** `mistral-5-nano` (`Mistral 5 Nano 95B-A7B`, MXFP4 experts).
  - **Dense mid-size (16–32 GB GPUs):** `qwen3.8-27b`, `qwen3.5-9b`.
  - **Small / starter / CPU models (1–8 GB):** `qwen3.5-0.8b`, `qwen3.5-2b`, `gemma-4-e2b`, `qwen3.5-4b`.
  - Vok also serves image, video, and voice models from the same binary — run `vok models` to list every model in your installed release.

---

## 7. Limits and known faults

- **vLLM leads at 64–256 users on RTX 5090:** Vok 0.6.8 trails vLLM nightly (`humming` + BF16 KV) by 7% to 9% at 64, 128, and 256 concurrent users on `Muse-Glimmer-1.5-30B`.
- **vLLM with FP8 KV was not measured:** it did not start on our clean machine because it needs `nvcc`. With it, vLLM may be faster still.
- **24 GB VRAM ceiling for 30B+ models:** Serving 32 concurrent slots of `Qwen4-35B-A3B` on RTX 3090 or RTX 4090 requires `--kv 4` and `--no-vision`.
- **Speculative drafting hurts at high batch:** DFlash 2 and MTP drafting help at 1–8 users, but at 32–256 users they consume extra compute and KV scratchpad. Pass `--drafts 0` for heavy multi-user workloads.
- **4-bit/8-bit KV is not bit-identical to 16-bit:** Although 1,199-question long-context accuracy was statistically unchanged (`p = 0.76`), greedy next-token choice differed on ~7% of positions.
- **Queueing and thermal throttling:** By default `--queue` matches `--slots`; increase `--queue` (or set `--queue 0`) for bursty traffic. Consumer 350–575 W cards can clock down under continuous 256-user load if airflow is poor.

---

## 8. How to report a different result

If you get a faster or slower number — on Vok, vLLM, or any other engine — open an issue at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with:

1. Output of `vok --version`, `vok doctor`, and `vok llm devices` (plus `nvidia-smi` or `rocm-smi` driver version).
2. Exact command line and model weights (filename or repo + commit/quant).
3. Workload settings (user count, prompt length, `max_tokens`, and whether thinking/reasoning was on or off).
4. All 3 round timings (total tok/s and TTFT p50) and any error counts.
