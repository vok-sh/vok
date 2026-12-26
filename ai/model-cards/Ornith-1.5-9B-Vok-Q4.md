---
language:
- en
- zh
- ko
- ja
- multilingual
license: mit
license_link: LICENSE
base_model: ornith-ai/Ornith-1.5-9B
base_model_relation: quantized
pipeline_tag: image-text-to-text
tags:
- vok
- ornith
- qwen3_5
- coding-agent
- quantized
- cb4
- codebook
- hadamard
- safetensors
- mtp
- speculative-decoding
- vision-language
- openai-compatible
- anthropic-compatible
- mcp
---

# Ornith-1.5-9B-Vok-Q4

Pre-converted multimodal Vok 4-bit codebook package of [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) (9B hybrid DeltaNet coding-agent model + 6-bit LM head + native MTP speculative head + vision tower). Fits inside an **8 GB consumer GPU** alongside `118K–122.5K` 4-bit KV cache positions with zero conversion on download.

> **Format & Compatibility:** Branches [`cb4`](https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4/tree/cb4) (`main`, identical weights). Run with `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: gizstack` in published `config.json`; fresh `vok convert` writes `vok`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **7.43 GB** (`6.92 GiB`) — `6.51 GB` model + `912.1 MB` on-demand vision tower + `9.11 MB` tokenizer/configs |
| **VRAM / System RAM** | **8 GB VRAM minimum** (verified on 8 GB RTX 4060 Laptop with `0.8 GB` compositor overhead and `1.47 GB` free) |
| **Quantization** | Hadamard 4-bit codebook (`cb4`) linears, 6-bit LM head, native MTP head |
| **Speculative drafter** | Built-in native MTP head (enabled by default; disable with `--drafts 0`) |
| **Modality** | Vision + text (`visual.safetensors` loaded on demand; pass `--no-vision` for text-only) |
| **Minimum runtime** | **`vok >= 0.4.6`** (Apache-2.0) |
| **License** | Weights: **MIT** ([`LICENSE`](LICENSE)) · Runtime (`vok` + `@vok/llm`): **Apache-2.0** |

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

| Hardware | Command | Notes |
| --- | --- | --- |
| **8 GB NVIDIA (RTX 4060 / 3060 Ti / 4070M)** *(verified)* | `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4 --port 8000 --slots 4 --context 65536 --kv 4 --rows 512` | Fits `~118K` 4-bit KV with `~1.4 GB` VRAM free for OS |
| **12–24 GB+ NVIDIA** | `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4 --port 8000 --slots 16 --context 131072 --kv 8` | Higher concurrency & 8-bit KV |
| **AMD ROCm / HIP (Strix Halo)** *(verified)* | `vok serve vok-sh/Ornith-1.5-9B-Vok-Q4 --port 8000 --slots 4 --context 32768 --kv 4` | `48.0 tok/s` greedy decode, `886–895 tok/s` 1K prefill |

Pre-download without serving via `vok pull vok-sh/Ornith-1.5-9B-Vok-Q4`. Interactive CLI chat: `vok chat vok-sh/Ornith-1.5-9B-Vok-Q4`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/Ornith-1.5-9B-Vok-Q4","messages":[{"role":"user","content":"Write a lock-free ring buffer in C with memory_order annotations."}],"max_tokens":512,"temperature":0}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`; configure Claude Code via `vok connect claude --url http://127.0.0.1:8000 --write --verify`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Benchmarks

Direct empirical measurements on Vok (`temperature=0`). The RTX 4060 Laptop ran with a live desktop compositor holding `0.8 GB` of its `8 GB` VRAM.

### 1× NVIDIA RTX 4060 Laptop (8 GB, `sm_89`)

| Workload | Setup | Result |
| --- | --- | ---: |
| Single-stream decode (`speed` harness, native MTP 56% accept) | `--slots 4 --kv 4` | **193 tok/s** (3.8× vs `51 tok/s` `--drafts 0`) |
| 2 concurrent streams (`speed` harness) | `--slots 4 --kv 4` | **359 tok/s** aggregate |
| Prefill (`1,024` tokens; `--rows 2048 / 1024 / 512 / 256`) | `--kv 4` | **1,532 / 1,532 / 1,530 / 1,492 tok/s** |
| Free VRAM remaining (`--rows 2048 / 512 / 256`) | `--kv 4` | `856 / 1,398 / 1,470 MiB` free |
| Shared KV pool capacity (default / `--context 65536 --kv 4`) | `--slots 4 --kv 4` | **122.5K** / **118.1K positions** |
| 6-turn coding agent (`1,500`-word tool outputs/turn, 1 / 2 agents) | `--slots 4 --context 65536 --kv 4` | **409 tok/s** / **314 tok/s** per answer (`3.3–3.6 s` later-turn TTFT, 0 OOM) |
| MTP vs external DFlash comparison (mixed prompt set, batch 1 / batch 4) | `--kv 4` | **122 vs 90 tok/s** (b1) · **357 vs 162 tok/s** (b4) |

*Note on MTP throughput range:* Speculative decode rate scales with prompt acceptance (`122 tok/s` on mixed prose/chat prompts, `193 tok/s` on structured code `speed` prompts, up to `409 tok/s` during repetitive multi-turn coding-agent edits).

### AMD Radeon 8060S (Strix Halo `gfx1151`, ROCm / HIP)

- Greedy single-stream decode: **48.0 tok/s** · 1K prefill: **886–895 tok/s**.

### Reproduce

The tables above reflect internal `speed` and coding-agent runs prior to VokBench; benchmark standard workloads on your own hardware with:

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --suite full --concs 1,2,4
```

## Precision, Quality & Limitations

- **Quantization fidelity status:** Upstream BF16 [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) reports `70.6%` SWE-bench Verified and `47.0%` Terminal-Bench 2.1. Those upstream BF16 figures have **not** been re-evaluated on this 4-bit Hadamard codebook (`cb4`) / 6-bit LM head conversion, and no formal BF16-vs-CB4 perplexity or KL table is published yet. Pass `--exact` whenever FP32 accumulation is needed.
- **Native MTP default:** Because built-in MTP outperformed an external DFlash drafter at both batch 1 (`122` vs `90 tok/s`) and batch 4 (`357` vs `162 tok/s`) with zero extra drafter VRAM, native MTP is enabled by default.
- **8 GB VRAM headroom:** Use `--kv 4 --rows 512` for `65K` multi-agent runs when sharing an 8 GB GPU with a desktop compositor (`~1.4 GB` free headroom).

## Supported Hardware & OS

Legend: **✓ Verified** (benchmarked end-to-end on physical hardware) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (RTX 4060M CUDA, Strix Halo ROCm). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install` (`sm_121` support); active preview. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; 9B throughput not yet benchmarked. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); CUDA/HIP loaders shipped, untested on this checkpoint. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Ada (RTX 4060 Laptop 8 GB `sm_89`), AMD RDNA 3.5 (Strix Halo `gfx1151`). **△** Blackwell (`sm_100`–`sm_121`), Ada 16–24 GB cards, Hopper/Ampere/Turing, discrete RDNA 3/4/2/CDNA, Apple Metal, multi-GPU, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Total footprint: **7.43 GB** (`7,431,330,946` bytes; full digests in [`SHA256SUMS.txt`](SHA256SUMS.txt), verify with `sha256sum -c SHA256SUMS.txt`).

| File | Size | Format / Role | SHA-256 (prefix) |
| --- | ---: | --- | --- |
| `model.safetensors` | 6.51 GB | Hadamard 4-bit codebook (`cb4`) + 6-bit head + MTP from [`ornith-ai/Ornith-1.5-9B`](https://huggingface.co/ornith-ai/Ornith-1.5-9B) | `73166d4d3c1cf4e0` |
| `visual.safetensors` | 912.1 MB | Native vision encoder (loaded on demand) | `292376abb7e1f6cb` |
| `tokenizer.json` + configs | 9.11 MB | Upstream tokenizer, Jinja chat template, generation config | see `SHA256SUMS.txt` |
| `LICENSE` | 1.1 KB | Upstream MIT License from `ornith-ai/Ornith-1.5-9B` | `dd679eda58300347` |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by Ornith AI. Weights retain the upstream [MIT License](LICENSE); the Vok toolchain and `@vok/llm` are Apache-2.0. Changelog: [vok.sh/changelog](https://vok.sh/changelog) · Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{ornith-1.5-9b-vok-q4,
  title        = {Ornith-1.5-9B-Vok-Q4: Hadamard 4-Bit Codebook Weights for 8 GB Consumer GPUs},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4}},
  note         = {Quantized from ornith-ai/Ornith-1.5-9B (MIT)}
}
```
