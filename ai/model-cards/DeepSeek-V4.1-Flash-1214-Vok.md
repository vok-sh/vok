---
language:
- en
- zh
- multilingual
license: mit
license_link: LICENSE
base_model: deepseek-ai/DeepSeek-V4.1-Flash-1214
base_model_relation: quantized
pipeline_tag: text-generation
tags:
- vok
- deepseek
- moe
- quantized
- fp4
- safetensors
- text-generation
- openai-compatible
- anthropic-compatible
- mcp
---

# DeepSeek-V4.1-Flash-1214-Vok

Pre-converted **text-only, mixed-precision** Vok package of [`deepseek-ai/DeepSeek-V4.1-Flash-1214`](https://huggingface.co/deepseek-ai/DeepSeek-V4.1-Flash-1214), retaining all 384 routed experts per layer for single-GPU + high-RAM tiered serving.

> **Format & Compatibility:** Branches [`fp4`](https://huggingface.co/vok-sh/DeepSeek-V4.1-Flash-1214-Vok/tree/fp4) (`main`, identical weights; branch name denotes the Vok package layout while precision varies by tensor). Run with `vok serve vok-sh/DeepSeek-V4.1-Flash-1214-Vok`. Uses the [Vok safetensors layout](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) (`quant_method: vok` or legacy `gizstack` in `config.json`). Not directly loadable by `transformers`, `vLLM`, `SGLang`, or `llama.cpp`.

## At a Glance

| Property | Specification |
| --- | --- |
| **Download size** | **356.9 GB** (`332.4 GiB`) — two required top-level safetensors (`150.1 GB` + `202.8 GB` = `352.9 GB`) + `4.0 GB` optional draft weights + tokenizer/configs |
| **VRAM / System RAM** | Verified on **1× 32 GB RTX 5090 + 249 GiB RAM** (GPU + host-RAM tiered); minimum RAM floor not yet measured; fast NVMe SSD recommended |
| **Quantization** | Mixed precision: 2-bit routed experts (all 384 experts/layer), FP4 selected backbone tensors, FP8 output head |
| **Speculative drafter** | Optional `4.0 GB` draft weights included; keep **disabled (`--drafts 0`)** for tiered serving |
| **Modality / omissions** | **Text-only** — vision encoder omitted |
| **Minimum runtime** | **`vok >= 0.4.6`** (minimum compatible: `0.3.6`) |
| **License** | Weights: **MIT** ([`LICENSE`](LICENSE)) · Runtime (`vok` + `@vok/llm`): **Apache-2.0** |

## Quick Start

### 1. Install or Upgrade `vok`

```sh
# Linux (x86-64, ARM64) & macOS (Apple Silicon, Intel)
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
```

```powershell
# Windows x64 (PowerShell)
$env:VOK_INSTALL_PROFILE='ai'; irm https://vok.sh/install.ps1 | iex
```

Existing installations: run `vok upgrade && vok component upgrade --yes` and verify `vok --version` (`>= 0.4.6`). Offline SHA-256-verified release archives are published at [vok.sh/packages](https://vok.sh/packages) (with `SHA256SUMS` mirrored at [GitHub Releases](https://github.com/vok-sh/vok/releases/latest)).

### 2. Start Serving

| Workload | Command | Notes |
| --- | --- | --- |
| **Single interactive session** | `vok serve vok-sh/DeepSeek-V4.1-Flash-1214-Vok --context 16384 --slots 1 --rows 1024 --kv 8 --no-vision --drafts 0` | Verified on 1× RTX 5090 + 249 GiB RAM (`46.5–60.8 tok/s`) |
| **Concurrent batch serving** | `vok serve vok-sh/DeepSeek-V4.1-Flash-1214-Vok --context 16384 --slots 32 --rows 2048 --kv 8 --no-vision --drafts 0` | Verified up to 32 concurrent coding streams (`84.0 tok/s` agg) |

Leave speculative decoding off (`--drafts 0`) in tiered mode: enabling up to 4 draft tokens reduced chat decode from `46.5` to [`32.5 tok/s`](https://bench.vok.sh/runs/run-01a275149e1faba9788d). Pre-download without serving via `vok pull vok-sh/DeepSeek-V4.1-Flash-1214-Vok`.

### 3. Send a Request

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"vok-sh/DeepSeek-V4.1-Flash-1214-Vok","messages":[{"role":"user","content":"Hello"}],"temperature":0,"max_tokens":256}'
```

Supported endpoints: OpenAI (`/v1/chat/completions`, `/v1/responses`, `/v1/completions`), native Anthropic (`/v1/messages`, configure Claude Code via `vok connect claude`), MCP (`/mcp`), localhost `/monitor`, and VRAM release (`POST /v1/sleep` / `/v1/wake` on Linux CUDA, `/api/models/unload` on any OS).

## Benchmarks

Self-reported [VokBench](https://bench.vok.sh/models/deepseek-v4.1-flash-1214) runs on a warm server (startup excluded, zero request errors).

### Single Request (`--slots 1 --rows 1024 --context 16384 --kv 8 --drafts 0`)

| Workload | Input tokens | Output tokens | TTFT | Decode tok/s | Total time |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Chat](https://bench.vok.sh/runs/run-01a275195e36d61c80fd) | 53 | 392 | 753 ms | **46.5** | 9.16 s |
| [Prose](https://bench.vok.sh/runs/run-01a275195e38d84024cc) | 47 | 512 | 596 ms | **51.1** | 10.60 s |
| [Code](https://bench.vok.sh/runs/run-01a275195e39cc66738a) | 42 | 512 | 686 ms | **53.5** | 10.23 s |
| [JSON](https://bench.vok.sh/runs/run-01a275195e3a4ffee220) | 57 | 512 | 948 ms | **60.8** | 9.36 s |

On a [2,407-token fresh prompt](https://bench.vok.sh/runs/run-01a275195e3be0e7758d) (0 cached tokens), TTFT was **4.05 s** (**594 input tok/s** including request overhead).

### Concurrent Coding (`--slots 32 --rows 2048 --context 16384 --kv 8 --drafts 0`)

Distinct coding prompts, 256-token output cap; batch throughput includes prompt processing across all requests.

| Requests | Output tokens | Wall time | Median TTFT | Aggregate tok/s | Mean tok/s / req |
| ---: | ---: | ---: | ---: | ---: | ---: |
| [2](https://bench.vok.sh/runs/run-01a27526086f8489816d) | 512 | 11.60 s | 938 ms | **44.1** | 22.1 |
| [4](https://bench.vok.sh/runs/run-01a2752608700fa0459f) | 1,024 | 17.41 s | 989 ms | **58.8** | 14.7 |
| [8](https://bench.vok.sh/runs/run-01a275260872a0ca98d9) | 2,048 | 31.45 s | 1,314 ms | **65.1** | 8.1 |
| [32](https://bench.vok.sh/runs/run-01a2751f351339d91317) | 8,064 | 96.00 s | 2,146 ms | **84.0** | 2.6 |

### Test Conditions & Reproduction

- **Hardware & OS:** 1× RTX 5090 (32 GB, 400 W limit, PCIe 5.0 ×16), AMD Ryzen 9 9950X, 249 GiB usable system RAM, Ubuntu 22.04 container, Linux 6.8, NVIDIA driver `615.71.09`.
- **Settings:** `temperature=0`, thinking disabled, `--context 16384 --kv 8 --no-vision --drafts 0`, measured with `VokBench suite-v1` (smaller batches reused prompts during an upload; a local checksum overlapped part of the 32-request run).

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --suite full --concs 2,4,8,32 --no-thinking
```

## Precision, Quality & Limitations

- **Mixed-precision quantization:** Retains all 384 routed experts per layer at 2-bit precision, with FP4 selected backbone weights and an FP8 output head so the checkpoint streams over PCIe from host RAM onto a single 32 GB GPU.
- **Quality status:** Passed arithmetic, strict JSON schema, and needle retrieval spot checks. Generated code was not executed, and no formal perplexity or MMLU/HumanEval delta against the upstream checkpoint has been published yet.
- **Limitations:** Text-only (vision encoder omitted); minimum system RAM floor below 249 GiB is unmeasured; speculative drafting hurts throughput in PCIe-tiered mode (`--drafts 0` recommended).

## Supported Hardware & OS

Legend: **✓ Verified** (tested end-to-end on physical hardware) · **△ Preview / Partial** · **— Unsupported**.

| OS / Platform | Status | Notes |
| --- | :---: | --- |
| **Linux x86-64** (`glibc 2.27+`) | **✓** | Primary verified platform (1× RTX 5090 + 249 GiB RAM). |
| **Linux ARM64 (`aarch64`)** | **△** | Native binary via `vok.sh/install`; untested on this 357 GB checkpoint. |
| **Linux x86-64 (Alpine / `musl`)** | **△** | Static CLI & CPU inference run natively; vendor GPU drivers require `glibc`. |
| **macOS Apple Silicon (`arm64`)** | **△** | Native Metal preview; requires high unified memory, untested on this checkpoint. |
| **macOS Intel (`x86_64`)** | **△** | CLI & CPU fallback only. |
| **Windows x64** | **△** | Native preview (`install.ps1`); untested on this checkpoint. |
| **Windows ARM64** | **—** | No native binary (`install.ps1` falls back to x64 emulation). |

**GPU Backends:** **✓** NVIDIA Blackwell (`sm_120` RTX 5090 + 249 GiB RAM). **△** Multi-GPU / high-RAM Blackwell, Ada, Hopper, Ampere, AMD ROCm/HIP, Apple Metal, CPU fallback. **—** Intel Arc, Vulkan, SYCL, WebGPU. Report `△` issues at [github.com/vok-sh/vok/issues](https://github.com/vok-sh/vok/issues) with `vok doctor` output.

## Files, Provenance & Verification

Full file list and SHA-256 digests live in [`SHA256SUMS.txt`](SHA256SUMS.txt) (`sha256sum -c SHA256SUMS.txt`).

| Component | Size | Role & Source |
| --- | ---: | --- |
| Top-level safetensors (2 required files) | 352.9 GB (`150.1 GB` + `202.8 GB`) | Mixed-precision 2-bit routed experts, FP4 backbone, FP8 head — converted from [`deepseek-ai/DeepSeek-V4.1-Flash-1214@8108c1f4`](https://huggingface.co/deepseek-ai/DeepSeek-V4.1-Flash-1214/tree/8108c1f477ea07125394e8be834696f6f9b13cfe) |
| Optional draft weights | 4.0 GB | Speculative draft weights (keep `--drafts 0` for tiered serving) |
| Tokenizer, chat template, configs, `LICENSE` | < 20 MB | From the same upstream revision (original shard hashes were only partially recorded) |

### Open Source, Privacy & Offline Verification

- **Open source (`Apache-2.0`):** Compiler, runtime, GPU kernel IR (`VokHW`), CLI, and `@vok/llm` live at [github.com/vok-sh/vok](https://github.com/vok-sh/vok).
- **Signed releases & security:** Ed25519 + SHA-256 manifests at [vok.sh/api/releases](https://vok.sh/api/releases) and [vok.sh/packages](https://vok.sh/packages). Security policy: [vok.sh/security](https://vok.sh/security).
- **Zero telemetry & offline check:** Local serving requires no account and sends no prompt or usage telemetry. In an interactive terminal, `vok` performs an anonymous once-per-24h version check against `vok.sh/api/releases`; disable it with `VOK_NO_UPDATE_CHECK=1` (or `VOK_OFFLINE=1`). Once cached, verify 0 external `connect()` syscalls with `VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect vok serve /path/to/local/model` or `docker run --network=none`.

### License, Independence & Citation

Independent conversion by Giz Inc.; does not imply endorsement by DeepSeek. Weights retain DeepSeek's [MIT License](LICENSE); the Vok toolchain and `@vok/llm` are Apache-2.0. Questions & bug reports: [HF Discussions](https://huggingface.co/vok-sh/DeepSeek-V4.1-Flash-1214-Vok/discussions) · [GitHub Issues](https://github.com/vok-sh/vok/issues).

```bibtex
@misc{vok2026deepseekv41flash,
  title        = {DeepSeek-V4.1-Flash-1214-Vok: Mixed-Precision Vok Weights for Single-GPU Tiered Serving},
  author       = {Giz Inc.},
  year         = {2026},
  howpublished = {\url{https://huggingface.co/vok-sh/DeepSeek-V4.1-Flash-1214-Vok}},
  note         = {Converted from deepseek-ai/DeepSeek-V4.1-Flash-1214 at 8108c1f4 (MIT)}
}
```
