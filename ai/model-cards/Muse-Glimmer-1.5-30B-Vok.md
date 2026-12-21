---
language:
- en
- ko
- multilingual
license: apache-2.0
license_link: LICENSE
base_model:
- meta-models/Muse-Glimmer-1.5-30B
- meta-models/Muse-Glimmer-1.5-30B-assistant
base_model_relation: quantized
pipeline_tag: text-generation
tags:
- vok
- muse-glimmer
- quantized
- fp4
- safetensors
- dflash2
- speculative-decoding
- tool-calling
- openai-compatible
- anthropic-compatible
- mcp
---

# Muse-Glimmer-1.5-30B-Vok

Pre-converted **text-only** Vok package of Meta's 30B decoder ([`meta-models/Muse-Glimmer-1.5-30B`](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B)) bundled with its DFlash-2 block speculative drafter ([`meta-models/Muse-Glimmer-1.5-30B-assistant`](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B-assistant)).

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/Muse-Glimmer-1.5-30B-Vok/tree/fp4) (`main`, identical weights). Run with `vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in this package's `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **19.99 GB** (`18.62 GiB`) — `18.23 GB` target + `1.75 GB` DFlash-2 assistant + `12.4 MB` tokenizer/configs (**69.3%** smaller than `65.10 GB` BF16 pair; **12.9%** smaller than `22.95 GB` Meta NVFP4 + original assistant; zero local conversion) |
| **VRAM / System RAM** | **18.3–19.1 GiB** peak solo VRAM (24 GB+ GPU minimum; 32 GB RTX 5090 verified for 32-slot serving) |
| **Quantization** | Vok FP4 (`E2M1` + `E4M3` block scales) linear weights, FP8 output head, converted DFlash-2 assistant |
| **Speculative drafter** | Bundled DFlash-2 block drafter (`--draft block`, default; disable with `--drafts 0`) |
| **Modality / omissions** | **Text-only** — vision tower and projector omitted; chat template, tokenizer, and tool-call format included |
| **Minimum runtime** | **`vok >= 0.4.6`** (open source, Apache-2.0) |
| **License** | Weights: **Apache-2.0** + [Muse Glimmer Usage Policy](USAGE_POLICY.md) · Runtime (`vok` + `@vok/llm`): **Apache-2.0** |

## Quick Start

### 1. Install `vok`

```sh
# Linux (x86-64, ARM64) & macOS (Apple Silicon, Intel)
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
```

```powershell
# Windows x64 (PowerShell)
$env:VOK_INSTALL_PROFILE='ai'; irm https://vok.sh/install.ps1 | iex
```

Offline SHA-256-verified release archives are published at [vok.sh/packages](https://vok.sh/packages) (with `SHA256SUMS` mirrored at [GitHub Releases](https://github.com/vok-sh/vok/releases/latest)).

### 2. Start Serving

| Workload | Command | Notes |
| --- | --- | --- |
| **Interactive coding (1 slot)** | `vok serve glimmer=vok-sh/Muse-Glimmer-1.5-30B-Vok --device gpu:0 --port 8000 --slots 1 --context 32768 --kv 8 --draft block --drafts 127` | `18.3 GiB` peak VRAM on 1 slot |
| **Multi-user serving (32 slots)** | `vok serve glimmer=vok-sh/Muse-Glimmer-1.5-30B-Vok --device gpu:0 --port 8000 --slots 32 --context 32768 --rows 1024 --kv 8 --draft block --drafts 127` | Verified on 32 GB RTX 5090 (`455,200` shared KV8 positions) |
| **Long context** | `vok serve glimmer=vok-sh/Muse-Glimmer-1.5-30B-Vok --device gpu:0 --port 8000 --slots 4 --context 262144 --kv 8 --draft block --drafts 127` | Inspect shared KV pool size in startup log |
| **Strict FP32 accumulation** | `vok serve glimmer=vok-sh/Muse-Glimmer-1.5-30B-Vok --device gpu:0 --port 8000 --slots 1 --context 32768 --kv 16 --drafts 0 --exact` | Exact FP32 matmul reference mode |

*Flags:* `glimmer=` assigns a short request alias (omit it to query `"model":"vok-sh/Muse-Glimmer-1.5-30B-Vok"` directly). The DFlash-2 assistant proposes 16-position neural blocks; `--drafts 127` additionally enables longer context-recall spans from prior text (every proposed token is verified by the target model). Slots share one paged KV pool (`--context` is a per-request cap, not a per-slot reservation). Pre-download without serving via `vok pull vok-sh/Muse-Glimmer-1.5-30B-Vok`, or chat in the terminal via `vok chat vok-sh/Muse-Glimmer-1.5-30B-Vok`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H 'Content-Type: application/json' \
  -d '{"model":"glimmer","messages":[{"role":"user","content":"In Rust, merge overlapping half-open intervals. Include edge cases."}],"temperature":0,"reasoning_effort":"none","max_tokens":512}'
```

Omit `reasoning_effort` (or pass `"none"`) for direct answers, or pass `"low"` / `"medium"` / `"high"` / `"xhigh"` to receive reasoning separated into `message.reasoning_content` (and `delta.reasoning_content` over SSE). Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`, configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and Linux CUDA VRAM sleep/wake (`POST /v1/sleep`, `/v1/wake`).

## Benchmarks

All results below are from the latest measured build (**Vok `fe3b08b94`**, 19 Dec 2026 UTC) on a single **RTX 5090 (32 GB, 600 W)** running self-reported [VokBench 0.2.0](https://github.com/vok-sh/vokbench/commit/a68fde95145e7fdd8ef939df53d52966563c7d29) suites over loopback HTTP with zero request errors and all functional gates passing (arithmetic, strict JSON schema, long-context needle retrieval).

**Summary (apples-to-apples 8-bit KV: Vok KV8 vs vLLM FP8 KV):** Vok KV8 returned the first token faster on all 11 workloads and led on 7 of 11 throughput measures — including `solo-code` (**503.9** vs `483.6` tok/s, +4.2%), `prefill-16k` (**13,080.3** vs `9,690.5` tok/s, +35.0%), and `parallel-32x` (**1,992.7** vs `1,064.7` tok/s, +87.2%, finishing 8,192 tokens in `4.11 s` vs `7.69 s`). vLLM led on `solo-prose`, `solo-json` (`537.9` vs `503.9`), `parallel-4x`, and staggered `agents-32x`. With **Vok KV16**, `solo-json` reached **644.8 tok/s** (+19.9% vs vLLM) while `solo-code` measured `385.7 tok/s`.

### Full Suite (`VokBench 0.2.0`, 1× RTX 5090 600 W)

Each cell shows **tokens/s / TTFT (ms)**. Prefill rows report fresh input tokens/s; concurrent rows report aggregate output tokens/s and median TTFT. Each link opens the full VokBench run record.

| Workload | Vok KV8 *(default)* | Vok KV16 | vLLM 0.35.0 FP8 KV |
| --- | ---: | ---: | ---: |
| `solo-conv` | [136.5](https://bench.vok.sh/runs/run-01a290295885a04e6578) / 26 | [123.5](https://bench.vok.sh/runs/run-01a2902a45557c926f2b) / 26 | [128.7](https://bench.vok.sh/runs/run-01a28f83e1bed6731cc1) / 45 |
| `solo-prose` | [138.2](https://bench.vok.sh/runs/run-01a290295886031d3a08) / 19 | [152.4](https://bench.vok.sh/runs/run-01a2902a4556557c503b) / 18 | [141.5](https://bench.vok.sh/runs/run-01a28f83e1c008cf3336) / 47 |
| `solo-code` | [503.9](https://bench.vok.sh/runs/run-01a2902958879030307b) / 19 | [385.7](https://bench.vok.sh/runs/run-01a2902a455797cca687) / 19 | [483.6](https://bench.vok.sh/runs/run-01a28f83e1c1fcabd236) / 47 |
| `solo-json` | [503.9](https://bench.vok.sh/runs/run-01a290295888661898ea) / 26 | [644.8](https://bench.vok.sh/runs/run-01a2902a4558a6d2c486) / 26 | [537.9](https://bench.vok.sh/runs/run-01a28f83e1c2af69ef70) / 47 |
| `prefill-2k` | [15,372](https://bench.vok.sh/runs/run-01a2902958898fb7e0cf) / 164 | [15,372](https://bench.vok.sh/runs/run-01a2902a4559a49f82ec) / 164 | [10,087.6](https://bench.vok.sh/runs/run-01a28f83e1c32cf7becf) / 251 |
| `prefill-16k` | [13,080.3](https://bench.vok.sh/runs/run-01a29029588a0a78d972) / 1,469 | [12,835.7](https://bench.vok.sh/runs/run-01a2902a455ad48091b7) / 1,497 | [9,690.5](https://bench.vok.sh/runs/run-01a28f83e1c4351037f6) / 1,984 |
| `parallel-4x` | [537.5](https://bench.vok.sh/runs/run-01a29029588b6283fc41) / 50 | [540.7](https://bench.vok.sh/runs/run-01a2902a455c343e29be) / 30 | [546.1](https://bench.vok.sh/runs/run-01a28f83e1c56274d596) / 118 |
| `parallel-8x` | [877.5](https://bench.vok.sh/runs/run-01a29029588b836e846d) / 58 | [920.0](https://bench.vok.sh/runs/run-01a2902a455dd5d94741) / 58 | [735.4](https://bench.vok.sh/runs/run-01a28f83e1c719f2cea8) / 180 |
| `parallel-16x` | [1,470.2](https://bench.vok.sh/runs/run-01a29029588cdb21b061) / 125 | [1,358.1](https://bench.vok.sh/runs/run-01a2902a455ebe43e7f2) / 123 | [938.8](https://bench.vok.sh/runs/run-01a28f83e1c8d3706b1d) / 321 |
| `parallel-32x` | [1,992.7](https://bench.vok.sh/runs/run-01a29029588d72908265) / 191 | [1,998.0](https://bench.vok.sh/runs/run-01a2902a455f8d90a7a0) / 196 | [1,064.7](https://bench.vok.sh/runs/run-01a28f83e1c80ae8c9af) / 589 |
| `agents-32x` | [735.6](https://bench.vok.sh/runs/run-01a29029588e319e553d) / 51 | [729.2](https://bench.vok.sh/runs/run-01a2902a4561bc824ffa) / 46 | [756.8](https://bench.vok.sh/runs/run-01a28f83e1ca3ed7b342) / 104 |

### Concurrent Polyglot Coding (`parallel-24x`, 512-token cap)

| Workload | Vok KV8 | Vok KV16 |
| --- | ---: | ---: |
| `parallel-24x` (24 distinct coding requests; vLLM suite did not include this workload) | [3,069.7](https://bench.vok.sh/runs/run-01a290298d8a96c74359) / 196 ms | [3,226.9](https://bench.vok.sh/runs/run-01a2902a5353c11f5bfa) / 195 ms |

### Test Conditions & Reproduction

- **Hardware & OS:** 1× NVIDIA GeForce RTX 5090 (32,607 MiB, factory 600 W limit), AMD Ryzen 9 9950X, Ubuntu 24.04.1, NVIDIA driver `620.85.02`. Startup and first-use tuning excluded; each column is a single full run.
- **Vok:** Commit [`fe3b08b94`](https://github.com/vok-sh/vok/commit/fe3b08b94d5d7647337362a42d7ed5107d71f762) (included in `v0.4.6+`) serving [this package (`c1cc898a`)](https://huggingface.co/vok-sh/Muse-Glimmer-1.5-30B-Vok/tree/c1cc898ad64f557ef240d21a2088a77f253ab174) with `--slots 32 --context 32768 --rows 1024 --prefix off --draft block --drafts 127` and `--kv 8` (`455,200` KV positions) or `--kv 16` (`241,824` KV positions).
- **vLLM:** `0.35.0` with [PR 75696](https://github.com/vllm-project/vllm/pull/75696/commits/9a768a06047ee64ea7c9b8598d4f3c67e3174162), Meta's official NVFP4 target and [NVFP4 assistant](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B-NVFP4-assistant/tree/29586efd3008f8df8f0c6fd573ec283e3cd85e43) (15 speculative tokens), FP8 KV (`559,124` reported positions), `--language-model-only --gpu-memory-utilization 0.94 --no-enable-prefix-caching --max-num-seqs 32 --max-model-len 32768`, direct-answer template suffix `<|start|>assistant to=user<|message|>`. Weights and chat templates differ slightly (182 vs 193 input tokens on `solo-code`), so this compares complete serving stacks.

```sh
vokbench run --url http://127.0.0.1:8000 --suite full --concs 4,8,16,32 --no-thinking
vokbench run --url http://127.0.0.1:8000 --suite swarm --prompt-set polyglot --concs 24 --max-tokens 512 --no-thinking
```

## Precision, Quality & Limitations

Vok FP4 packs NVFP4-style `E2M1` weights with `E4M3` block scales and an `FP8` output head. On NVIDIA Blackwell (`sm_120`/`sm_121`) this executes on native FP4 Tensor Cores; on Ada/Ampere/ROCm/Metal the same weights unpack in-kernel without re-conversion.

### KV Cache Quantization Fidelity

Next-token distributions at 31 positions of a 512-token code sample on the converted target in `--exact` mode versus 16-bit KV:

| Key / Value bits | Mean KL divergence | Top-1 agreement |
| --- | ---: | ---: |
| **8 / 8** *(default)* | `0.000102` | **100%** |
| **8 / 4** | `0.001692` | **100%** |
| **4 / 4** | `0.012513` | `93%` |

### Fast FP4 Activation Path vs `--exact`

In an 8-request greedy replay (mixed English/Korean prompts, 48-token cap) comparing fast W4A4/FP4 activation kernels against a single-row target-only reference with drafting disabled on the same converted weights (tolerance: logit gap ≤ 1% of max `|logit|` per row):

| Mode | Tokens checked | Greedy argmax diffs | Outside 1% logit tolerance |
| --- | ---: | ---: | ---: |
| Fast KV8 | 330 | 9 | 5 |
| Fast KV16 | 348 | 11 | 8 |
| **KV8 + `--exact`** | 342 | **0** | **0** |

The small divergence in fast mode comes from low-precision FP4 activation rounding (normal for W4A4 Tensor Core paths); pass `--exact` whenever FP32 accumulation is required over peak throughput.

### Functional Spot Check (14 Code & Format Tasks)

Single-stream greedy (`temperature=0`, `seed=42`, `max_tokens=1024`; inspects answers and formats, does not execute generated code):

| Cache | `reasoning_effort` | Code | Format | Total |
| --- | --- | ---: | ---: | ---: |
| KV8 | `none` | 5 / 7 | 6 / 7 | **11 / 14** |
| KV16 | `none` | 6 / 7 | 6 / 7 | **12 / 14** |
| KV8 | `low` | 7 / 7 | 6 / 7 | **13 / 14** |
| KV16 | `low` | 7 / 7 | 6 / 7 | **13 / 14** |

All four runs passed both JSON tasks and failed the lipogram ("avoid the letter e") prompt; `reasoning_effort: "low"` corrected the sorting tasks.

### Limitations

- **No BF16-vs-FP4 benchmark suite yet:** Precision checks above compare KV bit-widths and fast vs `--exact` on the converted FP4 weights; full MMLU/perplexity deltas against the upstream BF16 checkpoint have not been published.
- **Text-only:** Vision tower and multimodal projector are omitted.
- **Logit-shaping disables drafting:** Options such as `response_format` grammar, penalties, `logit_bias`, and `logprobs` run without speculative drafts.

## Supported Hardware & OS

Legend: **✓ Verified** (tested end-to-end on physical hardware) · **△ Preview / Partial** (code path shipped, not verified on all cards/OSes for this checkpoint) · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (RTX 5090 CUDA). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install` (`sm_121` support); untested on this checkpoint. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI and CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; untested on this 30B checkpoint. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only (Metal targets Apple Silicon). |
| **Windows x64** | **△** | Native preview (`install.ps1`); CUDA/HIP loaders shipped, untested on this checkpoint. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Blackwell (`sm_120` RTX 5090). **△** Blackwell B200/RTX PRO 6000/GB10, Ada (`sm_89`: 24 GB+ RTX 4090), Hopper/Ampere (`sm_90`/`80`/`86`), AMD ROCm/HIP (`gfx11xx`/`gfx12xx`/`gfx90a`+), Apple Metal, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

| File | Size (decimal) | Role & Pinned Upstream Source |
| --- | ---: | --- |
| `model.safetensors` | 18.23 GB | Vok FP4 linears + FP8 head, text decoder only — from [`meta-models/Muse-Glimmer-1.5-30B@4bc2b405`](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B/tree/4bc2b4050e6e7ea0d989131dbe55d7eb5b1a72aa) |
| `drafter/model.safetensors` | 1.75 GB | Converted DFlash-2 block drafter — from [`meta-models/Muse-Glimmer-1.5-30B-assistant@f8417c12`](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B-assistant/tree/f8417c127ef82fd30337acd210ea2a89c9f9f65c) |
| Tokenizer, template, configs | 12.4 MB | Text assets from the same upstream revisions (`LICENSE`, `USAGE_POLICY.md`, [`SHA256SUMS.txt`](SHA256SUMS.txt)) |

Verify a full local checkout (with Git LFS objects) via `sha256sum -c SHA256SUMS.txt`. Repeated conversion from the pinned BF16 revisions matched both published safetensors digests byte for byte.

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` inference plugin live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc. with no additional training; does not imply endorsement by Meta. Weights retain the upstream [Apache-2.0 license](LICENSE) and [Muse Glimmer Usage Policy](USAGE_POLICY.md) (see also the [original model card](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B)). Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Muse-Glimmer-1.5-30B-Vok/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{vok2026museglimmer15,
  title        = {Muse-Glimmer-1.5-30B-Vok: Text-Only FP4 Weights and Bundled DFlash-2 Drafter for Vok},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Muse-Glimmer-1.5-30B-Vok}},
  note         = {Converted from meta-models/Muse-Glimmer-1.5-30B and meta-models/Muse-Glimmer-1.5-30B-assistant (Apache-2.0)}
}
```
