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

A 30B text chat and coding model from Meta for [Vok](https://github.com/vok-sh/vok), a local AI engine, ready to run in 4 bits. It does not read pictures. Converted from [`meta-models/Muse-Glimmer-1.5-30B`](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B), with its drafter [`Muse-Glimmer-1.5-30B-assistant`](https://huggingface.co/meta-models/Muse-Glimmer-1.5-30B-assistant) for speed.

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok` · **Needs:** a 24 GB GPU · [Will it run on my GPU?](#supported-hardware--os)

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/muse-glimmer-1.5-30b)**: RTX 5090 [238.3](https://bench.vok.sh/runs/run-01a2ca669e53591756ef) tokens per second for one chat (Vok 0.6.7 pre-release, 2026-12-31)

<!-- /vokbench -->

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/Muse-Glimmer-1.5-30B-Vok/tree/fp4) (`main`, identical weights). Run with `vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **19.99 GB** (`18.62 GiB`) — `18.23 GB` target + `1.75 GB` DFlash-2 assistant + `12.4 MB` tokenizer/configs (**69.3%** smaller than `65.10 GB` BF16 pair; **12.9%** smaller than `22.95 GB` Meta NVFP4 + original assistant; zero local conversion) |
| **VRAM / System RAM** | **18.3–19.1 GiB** peak solo VRAM (24 GB+ GPU minimum; 32 GB RTX 5090 verified for 32-slot serving) |
| **Quantization** | Vok FP4 linear weights, FP8 output head, converted DFlash-2 assistant |
| **Drafter** (guesses tokens ahead, the model checks them) | Bundled DFlash-2 block drafter (`--draft block`, default; disable with `--drafts 0`) |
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

## Supported Hardware & OS

<!-- hardware -->
**Vok very likely runs on your GPU.** This is about the engine; each model also needs enough memory.

- **Measured by us:** RTX 5090, RTX 4090, RTX PRO 6000, H100 and Strix Halo ([runs on VokBench](https://bench.vok.sh/llm)); RTX 4060 Laptop and M5 Pro (no current public run)
- **In our daily use, no public run:** RTX 3090, RTX 4070 Ti SUPER, RTX 4080
- **Reported by users:** RTX 5080, GTX 1080 Ti, RX 9070 XT and RX 6800 (on VokBench); RTX 5060 Ti, RTX 3080 Ti, RTX 3060, A10, DGX Spark and M4 Pro (elsewhere)
- **Untested, please try:** RTX 5070 and 5070 Ti, RTX 4060 and 4070, RTX 3070 and 3080, RTX 20, GTX 16, other GTX 10, A100, H200, B200, RX 9070, RX 7000 (RX 7900 XTX), other RX 6000, Instinct MI300X, all other Apple M1 to M5 (M3 Max)
- **Not yet:** Intel Arc ([follow the issue](https://github.com/vok-sh/vok/issues/14)), Windows on ARM. Alpine Linux and Intel Macs use the CPU only.

Use Linux, Windows x64 or macOS with a recent driver (AMD: ROCm on Linux, the HIP SDK on Windows). RTX 20, GTX and RX 6000 cards are slower.

**Out of memory?** Close other programs that use the GPU. Then lower `--slots`, `--context` or `--kv`, or add `--drafts 0 --no-vision`.

**It does not work?** [Open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor` and `vok llm devices`. We want to fix it.

<!-- /hardware -->

## Benchmarks

<!-- speed -->
| GPU | One chat, prose | One chat, code | Measured |
| --- | ---: | ---: | --- |
| RTX 5090 | [238.3](https://bench.vok.sh/runs/run-01a2ca669e53591756ef) | [506.6](https://bench.vok.sh/runs/run-01a2ca669e55aaa383b4) | Vok 0.6.7 pre-release, 2026-12-31 |
| RTX 4090 | [111.0](https://bench.vok.sh/runs/run-01a2ca7b033a5d419b5f) | [261.6](https://bench.vok.sh/runs/run-01a2ca7b033ded7378b5) | Vok 0.6.7 pre-release, 2026-12-31 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/muse-glimmer-1.5-30b) run of each GPU on 2026-12-31. Each number opens its run.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

On an RTX 4090, the drafter makes answers faster for one or a few users (one chat of prose: [111](https://bench.vok.sh/runs/run-01a2ca7b033a5d419b5f) against [52](https://bench.vok.sh/runs/run-01a2ca9977176c1b9a87) tokens per second) but slower in total for many (32 users: [789](https://bench.vok.sh/runs/run-01a2ca7b034b072982bb) against [1,012](https://bench.vok.sh/runs/run-01a2ca99772f11117c94)), so add `--drafts 0` from about 16 users. Both with `--slots 32 --context 32768 --kv 8`, Vok 0.6.7 pre-release.

Runs of other engines on the same GPU, with their commands, are on the same [VokBench page](https://bench.vok.sh/models/muse-glimmer-1.5-30b).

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
