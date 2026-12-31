# Hugging Face Model Cards (`huggingface.co/vok-sh`)

Canonical `README.md` sources for every published repository under [`huggingface.co/vok-sh`](https://huggingface.co/vok-sh), kept in sync with [vok.sh/inference](https://vok.sh/inference).

## Package & Branch Conventions

A model's weights in the [Vok weights format](https://vok.sh/docs/platform/llm-formats#the-vok-weights-format) live in one repository (no duplicate repos per format): new repositories use `vok-sh/MODEL-Vok`, while earlier repositories retain their published `vok-sh/MODEL-Vok-*` names for link and pull compatibility.

- **One branch per format:** `fp4`, `fp8`, `cb3`, `cb4`, `cb8`, `q4_k` ([Weight formats](https://vok.sh/docs/platform/llm-formats#weight-formats)). `main` holds the recommended default format and matches its named branch. `vok serve vok-sh/REPO:FORMAT` runs any branch.
- **Format compatibility:** Vok packages use Vok's own safetensors layout (`quant_method: vok` on fresh `vok convert`, or `quant_method: gizstack` on earlier published packages). Standard `transformers`, `vLLM`, `SGLang`, and `llama.cpp` loaders do not load them directly.
- **One card per repository:** Each `.md` file here is the canonical `README.md` for `main` and all format branches of that repository.
- **Branch checksums:** Published branches carry a checked-in `SHA256SUMS.txt` beside `README.md` (`sha256sum -c SHA256SUMS.txt` verifies a materialized checkout).
- **Exception:** `Ming-Image-0.2-Design-Text-Vok` uses per-layer sharded streaming files (`int4` on `main`, `int8` branch) rather than a single monolithic `model.safetensors`.

## Canonical Card Contract

All 12 model cards follow one dry, zero-emoji engineering specification:

1. **YAML frontmatter:** `language`, `license`, `license_link: LICENSE`, `base_model`, `base_model_relation: quantized`, `pipeline_tag`, `tags`.
2. **Summary & Format Callout:** in plain words what the model is (chat, pictures or not a chat model) and where it comes from; the memory it needs stands in the `vokbench` part (`needs` in `tools/ai/cards.vok`). Then the branch list and what cannot load it.
3. **At a Glance:** Download size (decimal GB + binary GiB), VRAM/RAM requirement, quantization details, drafter, modality, minimum semver (`vok >= 0.4.6`), and license.
4. **Quick Start:** Native Linux/macOS/Windows install (`vok.sh/install`, `vok.sh/install.ps1`, offline SHA-256 archives), hardware preset table using canonical top-level CLI (`vok serve`, `vok chat`, `vok pull`, `vok convert`, `vok connect`, `--device gpu:0,1` for sharding), and minimal API request.
5. **Supported Hardware & OS:** right after Quick Start, only the `hardware` part: the text of [`hardware.md`](hardware.md), the same in each card and page. The `memory` part of the Qwen4 card and vok.sh/inference is [`memory.md`](memory.md). Change them there and run `vok tools/ai/cards.vok write`. A card has no table of verified and untested cards: a card that nobody measured very likely works, and says so.
6. **Benchmarks:** the `vokbench` and `speed` parts, which `vok tools/ai/cards.vok speed` writes from VokBench (the newest run of each GPU), and the live chart where vok.sh has one. No speed written by hand, but for a model that VokBench does not have yet.
7. **Precision, Quality & Limitations:** Quantization mechanics, measured fidelity (or explicit statement when absent), and honest hardware/runtime limits.
8. **Files, Provenance & Verification:** File table, `sha256sum -c SHA256SUMS.txt`, Apache-2.0 open-source & security policy (`vok.sh/security`), honest offline verification (`VOK_NO_UPDATE_CHECK=1 strace -f -e trace=connect ...` disclosing the once-per-24h interactive update check), license/independence, and BibTeX citation.

## Repositories

| Model Card | Repository | Focus |
| --- | --- | --- |
| [NemoChonk-Nano-95B-A7B-Vok.md](NemoChonk-Nano-95B-A7B-Vok.md) | [`vok-sh/NemoChonk-Nano-95B-A7B-Vok`](https://huggingface.co/vok-sh/NemoChonk-Nano-95B-A7B-Vok) | Text-only 95B-A7B Mistral 5 hybrid (32 GDP + 8 SDSA + 512E MXFP4 MoE + native MTP, `55.64 GB`, RTX 5090 tiered verified) |
| [Muse-Glimmer-1.5-30B-Vok.md](Muse-Glimmer-1.5-30B-Vok.md) | [`vok-sh/Muse-Glimmer-1.5-30B-Vok`](https://huggingface.co/vok-sh/Muse-Glimmer-1.5-30B-Vok) | Text-only 30B decoder (`fp4` + FP8 head) and bundled DFlash-2 assistant (`19.99 GB`, RTX 5090 verified) |
| [Qwen4-35B-A3B-Vok-NV4.md](Qwen4-35B-A3B-Vok-NV4.md) | [`vok-sh/Qwen4-35B-A3B-Vok-NV4`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4) | Flagship 35B-A3B MoE + vision + DFlash-2/MTP: `fp4` (`main`), `cb3`, `fp8` |
| [Qwen3.8-Flash-Next-Vok.md](Qwen3.8-Flash-Next-Vok.md) | [`vok-sh/Qwen3.8-Flash-Next-Vok`](https://huggingface.co/vok-sh/Qwen3.8-Flash-Next-Vok) | 125B-A6B + 51B n-gram MoE (`fp4` + MTP; 96 GB PRO 6000 resident & 32 GB RTX 5090 tiered) |
| [DeepSeek-V4.1-Flash-1214-Vok.md](DeepSeek-V4.1-Flash-1214-Vok.md) | [`vok-sh/DeepSeek-V4.1-Flash-1214-Vok`](https://huggingface.co/vok-sh/DeepSeek-V4.1-Flash-1214-Vok) | Text-only mixed-precision 384-expert MoE (`356.9 GB`, 32 GB RTX 5090 + 249 GiB RAM tiered) |
| [Qwen3.8-27B-Vok-NV4.md](Qwen3.8-27B-Vok-NV4.md) | [`vok-sh/Qwen3.8-27B-Vok-NV4`](https://huggingface.co/vok-sh/Qwen3.8-27B-Vok-NV4) | Dense 27B W4A4 + NVFP4 KV (`742K` ctx) + DFlash-2 + vision |
| [Inkling-2-Mini-Vok-Q4.md](Inkling-2-Mini-Vok-Q4.md) | [`vok-sh/Inkling-2-Mini-Vok-Q4`](https://huggingface.co/vok-sh/Inkling-2-Mini-Vok-Q4) | Looped MoE (26.4B / 3.4B active, `cb4`) + DFlash-2 + vision (`15.54 GB`) |
| [Qwen3.5-9B-Vok-Q4.md](Qwen3.5-9B-Vok-Q4.md) | [`vok-sh/Qwen3.5-9B-Vok-Q4`](https://huggingface.co/vok-sh/Qwen3.5-9B-Vok-Q4) | 9B Hybrid DeltaNet + vision + native MTP (`cb4`, `7.43 GB` for 8 GB+ GPUs) |
| [Ornith-1.5-9B-Vok-Q4.md](Ornith-1.5-9B-Vok-Q4.md) | [`vok-sh/Ornith-1.5-9B-Vok-Q4`](https://huggingface.co/vok-sh/Ornith-1.5-9B-Vok-Q4) | 9B coding-agent DeltaNet + vision + native MTP (`cb4`, `7.43 GB` for 8 GB+ GPUs) |
| [Qwen3-VL-32B-L50-Vok-Q4.md](Qwen3-VL-32B-L50-Vok-Q4.md) | [`vok-sh/Qwen3-VL-32B-L50-Vok-Q4`](https://huggingface.co/vok-sh/Qwen3-VL-32B-L50-Vok-Q4) | Shared 50-layer multimodal conditioning encoder (`q4_k`) for MiniMax-H3 & H3-Image |
| [Qwen3-VL-4B-L35-Vok-Q8.md](Qwen3-VL-4B-L35-Vok-Q8.md) | [`vok-sh/Qwen3-VL-4B-L35-Vok-Q8`](https://huggingface.co/vok-sh/Qwen3-VL-4B-L35-Vok-Q8) | Shared 35-layer multimodal conditioning encoder (`cb8`) for FLUX.3 [klein] & Krea 2 Turbo |
| [Ming-Image-0.2-Design-Text-Vok.md](Ming-Image-0.2-Design-Text-Vok.md) | [`vok-sh/Ming-Image-0.2-Design-Text-Vok`](https://huggingface.co/vok-sh/Ming-Image-0.2-Design-Text-Vok) | Streaming multimodal conditioning encoder for Ming-Image 0.2 Design (`int4` on `main`, `int8` branch) |
