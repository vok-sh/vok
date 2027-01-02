---
language:
- en
- zh
- ko
- ja
- multilingual
license: apache-2.0
license_link: LICENSE
base_model:
- Qwen/Qwen4-35B-A3B
- RadixArk/Qwen4-35B-A3B-NVFP4
- RadixArk/Qwen4-35B-A3B-Dflash2
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- qwen
- qwen4
- moe
- quantized
- 4-bit
- fp4
- cb3
- fp8
- safetensors
- dflash2
- mtp
- speculative-decoding
- multimodal
- vision-language
- tool-calling
- openai-compatible
- anthropic-compatible
- mcp
---

# Qwen4-35B-A3B-Vok-NV4

A chat model that also reads pictures, for [Vok](https://github.com/vok-sh/vok), a local AI engine, ready to run. It has 35 billion weights and uses 3 billion for each token, so it is fast on one GPU. Converted from [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B).

<!-- vokbench -->
**Run it:** `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4` · **Needs:** an 8 GB GPU and 32 GB of RAM (faster from 24 GB) · [Will it run on my GPU?](#supported-hardware--os)

**[Speed on your GPU: VokBench](https://bench.vok.sh/models/qwen4-35b-a3b)**: RTX 5090 [591.0](https://bench.vok.sh/runs/run-01a2ca66a21ff13a68b9) tokens per second for one chat (Vok 0.6.7 pre-release, 2026-12-31)

<!-- /vokbench -->

## Which Model for My Memory?

<!-- memory -->
| Memory | Model | Command |
| --- | --- | --- |
| 8, 10 or 12 GB GPU | Qwen3.5 9B | `vok serve vok-sh/Qwen3.5-9B-Vok-Q4 --slots 4 --context 65536 --kv 4 --rows 512` |
| 16 GB GPU, 32 GB RAM | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 32 --kv 4` |
| 24 GB GPU, 32 GB RAM | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 4 --kv 8` (or `--slots 32 --context 32768 --kv 4 --no-vision --rows 1024` for 32 concurrent users; see [Many Users or Agents on One GPU](https://github.com/vok-sh/vok/blob/main/docs/guides/many-users.md)) |
| 32 GB GPU, 32 GB RAM | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 32 --context 32768 --kv 8` |
| Mac, 16 to 36 GB (untested) | Qwen3.5 9B | `vok serve vok-sh/Qwen3.5-9B-Vok-Q4 --slots 4 --context 32768 --kv 4` |
| Mac, 48 GB or more | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 4 --context 32768` |
| AMD Strix Halo | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 8 --context 8192 --kv 8` |

`--slots`: chats at the same time. `--context`: the most tokens in one chat. `--kv`: bits for the chat memory (fewer bits, less memory). `--rows`: prompt tokens read in one step.

<!-- /memory -->

More choices: [Other Set-Ups](#2-other-set-ups).

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/tree/fp4) (`main`, `35.28 GB`) · [`cb3`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/tree/cb3) (`23.34 GB`) · [`fp8`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/tree/fp8) (`49.79 GB`). Run with `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4[:FORMAT]`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

> **Updated 2026-12-23:** the `fp4` package gives better answers. It passes 57 to 59 of a user's 59 coding tests; the earlier one passed 31 to 35. Pull it again if you downloaded it before this date, and use `vok >= 0.4.16`, which also fixes wrong answers from the prompt cache.

## At a Glance

| Branch | Download Size | Minimum Hardware | Weights | Command |
| --- | ---: | --- | --- | --- |
| **`fp4`** (`main`) | **35.28 GB** (`32.9 GiB`) | 8–32 GB+ VRAM, 32 GB+ RAM | 4-bit experts, the rest in 8 bits | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4` |
| **`cb3`** | **23.34 GB** (`21.7 GiB`) | 12–16 GB VRAM, 16–24 GB RAM | 3-bit experts, the rest mostly in 4 bits: lower answer quality | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4:cb3` |
| **`fp8`** | **49.79 GB** (`46.4 GiB`) | 48–96 GB VRAM (PRO 6000, H100/H200, L40S, multi-GPU) | 8 bits | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4:fp8` |

- **Drafters** guess several tokens ahead and the model checks them: more speed, the same quality. Each branch has two, DFlash-2 (`409 MB`, default) and MTP (`872 MB`, `--draft mtp`); `--drafts 0` turns them off. Only the chosen one is loaded.
- **Pictures** use `visual.safetensors` (`893 MB`, loaded when needed; `--no-vision` leaves it out).
- **Minimum runtime & license:** **`vok >= 0.4.16`** · Weights, toolchain, and `@vok/llm` are **Apache-2.0**.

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

### 2. Other Set-Ups

The table [at the top](#which-model-for-my-memory) has a command for each memory size. These are for special cases:

| Set-up | Command | Notes |
| --- | --- | --- |
| **No flags** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4` | Vok sizes itself to the free memory; 4 chats, port 8000 |
| **8 GB GPU, 32 GB RAM** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 2 --context 8192 --kv 4 --rows 512` | Slower: most of the model stays in RAM (keep about 28 GB free) |
| **12 to 16 GB GPU, 16 to 24 GB RAM** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4:cb3` | Lower answer quality |
| **2 GPUs of 16 GB** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --device gpu:0,1 --slots 16 --reserve 1G` | One model over both (`--gpus` runs a copy on each) |
| **24 GB GPU, many users** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 32 --context 32768 --kv 4 --no-vision --rows 512` | No pictures: with them, the drafter does not fit beside 32 chats and answers are slower |
| **32 GB GPU, many users** | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 64 --kv 8` | |

Except for 24 and 32 GB, the `fp4` commands ran with the package of before December 23, which was 0.7 GB smaller. Vok moves more of the model to RAM when it must.

Chat in the terminal: `vok chat vok-sh/Qwen4-35B-A3B-Vok-NV4`.

### 3. Send a Request & APIs

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Qwen4-35B-A3B-Vok-NV4","messages":[{"role":"user","content":"Hello"}],"max_tokens":256}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`, `/v1/models` capabilities), native Anthropic (`/v1/messages`; auto-configure Claude Code via `vok connect claude --url http://127.0.0.1:8000 --write --verify`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS). Pass `--api-key KEY` (or `VOK_AI_API_KEY`) when binding `--host 0.0.0.0`.

Custom Qwen4 safetensors or GGUF finetunes can reuse this repo's drafter:

```sh
vok convert /path/to/Qwen4-Finetune ./Qwen4-Finetune-FP4 --weights fp4 --head fp8 --ngrams 4
vok serve ./Qwen4-Finetune-FP4 --drafter vok-sh/Qwen4-35B-A3B-Vok-NV4
```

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
| RTX 5090 | [591.0](https://bench.vok.sh/runs/run-01a2ca66a21ff13a68b9) | [858.7](https://bench.vok.sh/runs/run-01a2ca66a221d0d32039) | Vok 0.6.7 pre-release, 2026-12-31 |
| RTX 4090 | [367.2](https://bench.vok.sh/runs/run-01a2ca8be05499210918) | [547.9](https://bench.vok.sh/runs/run-01a2ca8be056709b7d35) | Vok 0.6.7 pre-release, 2026-12-31 |

Tokens per second for one request: the newest [VokBench](https://bench.vok.sh/models/qwen4-35b-a3b) run of each GPU on 2026-12-31. Each number opens its run.

Also on VokBench, with the earlier package: [RTX 5080](https://bench.vok.sh/runs/run-01a272a381ba98e04756), [AMD Strix Halo (Radeon 8060S)](https://bench.vok.sh/runs/run-01a2868e19e3c2aef7f3), [RX 9070 XT](https://bench.vok.sh/runs/run-01a2687acb8f621751c3), [RX 6800](https://bench.vok.sh/runs/run-01a2623314586b509479), [RTX 4060 Laptop](https://bench.vok.sh/runs/run-01a2859b7d3f63750cdc), [GTX 1080 Ti](https://bench.vok.sh/runs/run-01a26230c7cb5eba459e). These runs show that the GPU works, not today's speed. Some do not record the version or the command, or that the answers were checked.

Add your card: start the server, then run `vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit` (once before it: `vok bench login`), or submit from `http://127.0.0.1:8000/monitor`.

<!-- /speed -->

[![Vok speed on each GPU, from VokBench](https://vok.sh/vokbench/qwen4-35b-a3b.svg)](https://bench.vok.sh/models/qwen4-35b-a3b)

VokBench also compares Vok with other engines on the same machine.

## Precision, Quality & Limitations

- **Weights and chat memory:** in `fp4` the experts are 4-bit floats and the other layers are 8-bit; a table of `11.52 GB` stays in system RAM. `--kv 16|8|4|2` sets the bits of the chat memory; `--kv nv4` (4-bit floats) is for the RTX 50 series and newer. On RTX 4090 with the earlier `fp4` weights, `--kv 2` measures perplexity `5.942` vs `5.733` at `--kv 16`. Pass `--exact` for FP32 accumulation. An independent BF16-vs-FP4 MMLU/PPL suite is not yet published.
- **Language guard (`--script-guard`, on by default):** it stops stray Chinese characters in answers in other languages. In our 11 test prompts (Korean, Japanese, Russian, Hungarian) they appeared in 6 without it and in 0 with it, at the same speed; Chinese characters that belong there stayed (4 of 4). Turn it off with `--script-guard off`.
- **Drafting & media limits:** Logit-shaping options (`response_format`, penalties, `logit_bias`, `logprobs`) disable speculative drafting. Rare greedy tie-breaks can differ across batch widths due to floating-point reduction order. Video inputs require `ffmpeg` on `PATH` and `data:...;base64` URLs (`2 fps`, max `32` frames). `POST /v1/sleep` is Linux NVIDIA CUDA only.

## Files, Provenance & Verification

Full per-file SHA-256 digests live in [`SHA256SUMS.txt`](SHA256SUMS.txt) on each branch (`sha256sum -c SHA256SUMS.txt`).

| File (`fp4` / `main`, `35.28 GB`) | Size | Role / Precision | Upstream Source (Apache-2.0) |
| --- | ---: | --- | --- |
| `model.safetensors` | 21.57 GB | FP4 routed experts (RadixArk's calibrated values, repacked), FP8 backbone and head, Q8 router/indexer (`cb3`: 3-bit experts; `fp8`: FP8 linears) | [`RadixArk/Qwen4-35B-A3B-NVFP4`](https://huggingface.co/RadixArk/Qwen4-35B-A3B-NVFP4) at `b5e5f10` |
| `ngrams.safetensors` | 11.52 GB | Q4_0 hashed n-grams in host RAM (`cb3`: `6.4 GB` Q2_0) | [`RadixArk/Qwen4-35B-A3B-NVFP4`](https://huggingface.co/RadixArk/Qwen4-35B-A3B-NVFP4) (its FP8 PLE) |
| `visual.safetensors` | 893 MB | Native Qwen4 vision encoder (shared across all branches) | [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B) |
| `mtp/model.safetensors` | 872 MB | Updated Qwen4 native MTP drafter (`--draft mtp`) | [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B) |
| `drafter/model.safetensors` | 409 MB | Default DFlash-2 block drafter (`--draft block`) | [`RadixArk/Qwen4-35B-A3B-Dflash2`](https://huggingface.co/RadixArk/Qwen4-35B-A3B-Dflash2) |
| `tokenizer.json` + configs | 9.1 MB | Tokenizer, chat template, [`LICENSE`](LICENSE), [`SHA256SUMS.txt`](SHA256SUMS.txt) | [`Qwen/Qwen4-35B-A3B`](https://huggingface.co/Qwen/Qwen4-35B-A3B) |

Made with `vok convert --weights fp4 --head fp8 --ngrams 4 RadixArk/Qwen4-35B-A3B-NVFP4 OUT` on `vok 0.4.16`. The sources are in the table; the changes are the repacking and quantization described above.

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok); benchmark harness at [github.com/vok-sh/vokbench](https://github.com/vok-sh/vokbench).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Alibaba Cloud, Qwen, or RadixArk. Weights and runtime are Apache-2.0 ([`LICENSE`](LICENSE)). Changelog: [vok.sh/changelog](https://vok.sh/changelog) · Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{vok2026qwen4nv4,
  title        = {Qwen4-35B-A3B-Vok-NV4: FP4, CB3, and FP8 Vok Weights with DFlash-2 and MTP Drafters},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4}},
  note         = {Quantized from Qwen/Qwen4-35B-A3B and RadixArk/Qwen4-35B-A3B-NVFP4 (Apache-2.0) with RadixArk/Qwen4-35B-A3B-Dflash2 (Apache-2.0); benchmarks at https://bench.vok.sh/models/qwen4-35b-a3b}
}
```
