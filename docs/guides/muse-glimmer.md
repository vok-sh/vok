---
description: Run Muse-Glimmer-1.5-30B on one RTX 5090 with Vok 0.6.7, from first install and browser chat to serving 32 coding agents at once, with measured speeds, quality scores, and exact commands.
---
# Run Muse-Glimmer-1.5-30B on one RTX 5090

**Who wrote this:** we make [Vok](https://github.com/vok-sh/vok), one of the engines in the tables below. Where another engine is faster, where Vok 0.6.7 is slower than 0.6.6, or where Vok scores lower on quality, we say so.

This guide starts with a beginner path: install Vok, run one command, open the browser page, and connect a coding agent. The second half covers serving up to 32 agents at once, memory and context sizing, tools and APIs, measured speeds, answer quality, and how to reproduce every number.

For hardware choices, PCIe lanes, RAM and SSD sizing, larger models, and agent sandboxes, see [Local AI on 32 GB of VRAM, 64 GB of RAM and a PCIe 5.0 SSD](./local-ai-32gb.md).

## Start here (one user)

### 1. Install Vok and check your GPU

Install Vok with the AI profile:

```sh
# Linux (x86-64, ARM64) and macOS (Apple Silicon, Intel)
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
```

```powershell
# Windows x64 (PowerShell)
$env:VOK_INSTALL_PROFILE='ai'; irm https://vok.sh/install.ps1 | iex
```

Check that Vok sees your RTX 5090 and driver (`vok doctor` prints your NVIDIA card and driver version in 0.6.7):

```sh
vok doctor
vok llm devices
```

### 2. Start the model with one command

Start a local server on port 8000:

```sh
vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok
```

On the first run, Vok downloads the 19.99 GB model into your local cache and starts the server. You do not need an account, and no prompts leave your computer. Leave this terminal open while the server runs, and use a second terminal for the commands below.

- To download the files ahead of time without starting the server: `vok pull vok-sh/Muse-Glimmer-1.5-30B-Vok`
- To chat directly in your terminal instead of a browser: `vok chat vok-sh/Muse-Glimmer-1.5-30B-Vok`
- To run fully offline after the files are cached: set `VOK_OFFLINE=1` (or set `VOK_NO_UPDATE_CHECK=1` to disable the once-per-24-hour version check in interactive terminals).

### 3. Open the page in your browser

When the server is ready, open:

- `http://127.0.0.1:8000` to chat with the model in your browser.
- `http://127.0.0.1:8000/monitor` to watch live tokens per second, active slots, and GPU memory.

### 4. Connect a coding agent

Point a coding agent at your running server with `vok llm connect`. It supports `claude`, `codex`, `opencode`, `cursor`, `continue`, `cline`, `aider`, `openai`, and `anthropic`. For Claude Code:

```sh
vok llm connect claude --url http://127.0.0.1:8000 --write --verify
```

Replace `claude` with the tool you use. `--write` writes that tool's configuration file, and `--verify` checks that the running server answers.

## What this model is

`vok-sh/Muse-Glimmer-1.5-30B-Vok` is a 4-bit conversion of Meta's 30B text chat and coding model (`meta-models/Muse-Glimmer-1.5-30B`), bundled with its DFlash 2 drafter (`Muse-Glimmer-1.5-30B-assistant`). A drafter is a small helper model that guesses several tokens ahead while the main model verifies them in one step.

- **Download size:** 19.99 GB (18.62 GiB) total — 18.23 GB for the model, 1.75 GB for the DFlash 2 drafter, and 12.4 MB for the tokenizer and configs. That is 69.3% smaller than the 65.10 GB BF16 pair.
- **GPU memory:** 18.3 to 19.1 GiB peak VRAM for one user (fits on a 24 GB or 32 GB GPU with room for the KV cache, the memory that holds the active conversation so the GPU does not re-read it on every token).
- **Text only:** the vision tower and projector are omitted, so it does not read images.
- **Format:** Vok FP4 linear weights with an FP8 output head. Vok runs it directly with no local conversion step. Other engines (`llama.cpp`, `vLLM`, `SGLang`, `transformers`) do not load this file format.
- **License:** weights use Apache-2.0 with the Muse Glimmer Usage Policy; the Vok runtime uses Apache-2.0.

**Use Vok 0.6.7 or later for multiple users.** In Vok 0.6.6, concurrent requests that started with the same short prefix (up to 384 tokens, such as a shared system prompt) could wait behind one another for up to 60 seconds each when the DFlash 2 drafter was on. Vok 0.6.7 fixes that wait so concurrent requests run together.

## Many agents at once

To serve up to 32 coding agents at the same time on one 32 GB RTX 5090, raise `--slots` to 32 and set `--rows 1024` so the work buffer leaves enough VRAM for the shared KV cache:

```sh
vok serve glimmer=vok-sh/Muse-Glimmer-1.5-30B-Vok \
  --device gpu:0 --port 8000 --slots 32 --context 32768 --rows 1024 --kv 8 --draft block --drafts 127
```

Here is what each flag does:

- `glimmer=...` gives the model a short alias for API calls. Omit it to pass `"model": "vok-sh/Muse-Glimmer-1.5-30B-Vok"`.
- `--device gpu:0` pins the model to the first GPU.
- `--slots 32` allows up to 32 active requests at once (use `--slots 1` for a single-user server at 18.3 GiB peak VRAM).
- `--context 32768` caps each conversation at 32,768 tokens.
- `--rows 1024` caps the batch work buffer so the shared KV pool fits on a 32 GB card.
- `--kv 8` stores the KV cache in 8-bit FP8.
- `--draft block --drafts 127` turns on the bundled DFlash 2 block drafter and context-recall spans. Pass `--drafts 0` to turn drafting off.

Watch live throughput, active slots, and KV pool usage in your terminal:

```sh
vok monitor --url http://127.0.0.1:8000
```

To run several coding agents in separate project folders or git worktrees at once, Vok includes `vok crew` (preview). Initialize a crew config in your project with `vok crew init`, and see [A crew of coding agents](./crew.md) for the full workflow.

## Memory and context

All slots share one paged KV pool (`455,200` shared 8-bit KV positions on a 32 GB RTX 5090 with the 32-slot command above; peak VRAM is 28.3 GiB). `--context 32768` is a per-request cap, not a per-slot reservation, so short requests do not waste memory reserved for idle slots.

- **Need longer context per agent?** Lower `--slots` and raise `--context`, for example `--slots 4 --context 262144 --kv 8`. Check the shared KV pool size printed in the startup log.
- **Hit an out-of-memory error?** Close other GPU programs first. Then lower `--slots`, `--context`, or `--kv`, or pass `--drafts 0`.

## Tools, APIs, and reasoning

One `vok serve` process exposes:

- **OpenAI API:** `/v1/chat/completions`, `/v1/responses`, and `/v1/completions`
- **Anthropic API:** `/v1/messages`
- **MCP:** `/mcp`
- **Web UI:** `/` (browser chat) and `/monitor` (live metrics)

Send a test request over `/v1/chat/completions` (if you started the server without the `glimmer=` alias, pass `"model":"vok-sh/Muse-Glimmer-1.5-30B-Vok"`):

```sh
curl -sS http://127.0.0.1:8000/v1/chat/completions \
  -H 'Content-Type: application/json' \
  -d '{"model":"glimmer","messages":[{"role":"user","content":"Write a short function in Rust to merge overlapping intervals."}],"temperature":0,"reasoning_effort":"none","max_tokens":512}'
```

Omit `reasoning_effort` or set `"none"` for direct answers. Set `"low"`, `"medium"`, `"high"`, or `"xhigh"` to separate thinking steps into `reasoning_content`.

Tool calls work through the OpenAI and Anthropic tool schemas. Note that logit-shaping options (`response_format` grammar, repetition penalties, `logit_bias`, and `logprobs`) turn off speculative drafting for that request.

## Speed on one RTX 5090

All numbers below are medians on one RTX 5090 (32K context, DFlash 2 drafter, FP8/Q8 KV cache, thinking off). Full runs and commands are on [VokBench](https://bench.vok.sh/llm?model=muse-glimmer-1.5-30b&gpu=nvidia-geforce-rtx-5090).

### Vok 0.6.6 vs Vok 0.6.7

Medians of three runs on one RTX 5090 with DFlash 2 drafting on:

| Workload | Vok 0.6.6 | Vok 0.6.7 | Change |
| --- | ---: | ---: | --- |
| 32 users (total throughput) | 221 tok/s | 1,945 tok/s | Faster (prefix wait fixed) |
| 1 user, prose | 191 tok/s | 238 tok/s | Faster |
| 1 user, code | 413 tok/s | 506 tok/s | Faster |
| 1 user, JSON | 628 tok/s | 598 tok/s | Slower |

### One user (other engines)

Short prompts (50 to 200 tokens), 384 output tokens, tokens per second. Each linked number opens its [VokBench](https://bench.vok.sh/llm?model=muse-glimmer-1.5-30b&gpu=nvidia-geforce-rtx-5090) run.

| Engine (version, date) | Quant | Chat | Prose | Code | JSON |
| --- | --- | ---: | ---: | ---: | ---: |
| Vok 0.6.7 pre-release (`e76763f1a3`, 2026-12-31) | NVFP4 | [218](https://bench.vok.sh/runs/run-01a2ca669e51cf844d97) | [238](https://bench.vok.sh/runs/run-01a2ca669e53591756ef) | [507](https://bench.vok.sh/runs/run-01a2ca669e55aaa383b4) | [598](https://bench.vok.sh/runs/run-01a2ca669e57aa724615) |
| Basalt 0.12.0 (2026-12-31, local median¹) | NVFP4 | 271 | 304 | 515 | 664 |
| Basalt 0.10.0 (2026-12-21) | NVFP4 | [262](https://bench.vok.sh/runs/run-01a299593793e550fb97) | [228](https://bench.vok.sh/runs/run-01a2995937957247cf03) | [403](https://bench.vok.sh/runs/run-01a29959379686883c77) | [514](https://bench.vok.sh/runs/run-01a29959379716a0aa24) |
| vLLM 0.35.0 (2026-12-19) | NVFP4 | [129](https://bench.vok.sh/runs/run-01a28f83e1bed6731cc1) | [142](https://bench.vok.sh/runs/run-01a28f83e1c008cf3336) | [484](https://bench.vok.sh/runs/run-01a28f83e1c1fcabd236) | [538](https://bench.vok.sh/runs/run-01a28f83e1c2af69ef70) |
| llama.cpp b13522 (2026-12-19) | Q4_K | [201](https://bench.vok.sh/runs/run-01a28f6cb2f7698cab89) | [125](https://bench.vok.sh/runs/run-01a28f6cb2f9703f796c) | [374](https://bench.vok.sh/runs/run-01a28f6cb2faa88e1829) | [479](https://bench.vok.sh/runs/run-01a28f6cb2fc9ea91fe2) |

For one user, **Basalt 0.12.0 is faster than Vok in all four rows** (and Basalt 0.10.0 on VokBench is also faster on chat: 262 vs 218). If you run only one user at a time on an RTX 5090, Basalt is faster.

### Many users at once (4 to 32 users)

Total tokens per second across all users, 256 output tokens per user:

| Engine (version, date) | Quant | 4 users | 8 users | 16 users | 32 users |
| --- | --- | ---: | ---: | ---: | ---: |
| Vok 0.6.7 (release median) | NVFP4 | — | — | — | 1,945 |
| Vok 0.6.7 pre-release (`e76763f1a3`, 2026-12-31) | NVFP4 | [631](https://bench.vok.sh/runs/run-01a2ca7e8e1a15f101c3) | [1,064](https://bench.vok.sh/runs/run-01a2ca7e8e1da2c184fd) | [1,511](https://bench.vok.sh/runs/run-01a2ca7e8e2073e59f39) | [1,927](https://bench.vok.sh/runs/run-01a2ca7e8e22fb7d7c5f) |
| Basalt 0.12.0 (2026-12-31, local median¹) | NVFP4 | 746 | 972 | 1,179 | 1,779 |
| Basalt 0.10.0 (2026-12-21) | NVFP4 | [504](https://bench.vok.sh/runs/run-01a29959379baa21797a) | [603](https://bench.vok.sh/runs/run-01a29959379c961aaf09) | [894](https://bench.vok.sh/runs/run-01a29959379d3424277d) | [1,166](https://bench.vok.sh/runs/run-01a29959379e19bbfb38) |
| vLLM 0.35.0 (2026-12-19) | NVFP4 | [546](https://bench.vok.sh/runs/run-01a28f83e1c56274d596) | [735](https://bench.vok.sh/runs/run-01a28f83e1c719f2cea8) | [939](https://bench.vok.sh/runs/run-01a28f83e1c8d3706b1d) | [1,065](https://bench.vok.sh/runs/run-01a28f83e1c80ae8c9af) |
| llama.cpp b13522 (2026-12-19) | Q4_K | [299](https://bench.vok.sh/runs/run-01a28f6cb2fef594226c) | [372](https://bench.vok.sh/runs/run-01a28f6cb2ffea8d6ead) | [406](https://bench.vok.sh/runs/run-01a28f6cb30000b6361d) | [425](https://bench.vok.sh/runs/run-01a28f6cb301119a9dc4) |

¹ Basalt 0.12.0 numbers are medians of three runs on 2026-12-31 on the same RTX 5090 with its drafter on (`--spec 16`); they are not submitted to VokBench yet, so they have no run links. The vLLM and llama.cpp runs are from 2026-12-19; newer versions can be faster.

With 4 users, Basalt 0.12.0 is faster than Vok (746 vs 631). From 8 users upward, Vok is ahead; at 32 users, Vok pre-release leads Basalt 0.12.0 by 8% (1,927 vs 1,779).

On Vok 0.6.7 pre-release, median first-token latency and per-user speed were: 47 ms (158 tok/s per user) at 4 users, 93 ms (133 tok/s) at 8 users, 286 ms (94.4 tok/s) at 16 users, and 639 ms (60.2 tok/s) at 32 users.

## Answer quality

We scored Vok and Basalt 0.12.0 on the same frozen prompt set (`temperature=0`, `reasoning_effort="low"`, 8-bit KV cache, 32K context) across 9 suites: GSM8K, GSM8K-KO, HumanEval+, MBPP+, IFEval, KMMLU, MMLU-Pro, Needle-30K, and tool calling.

| Engine and mode | Users | Questions | Score | Difference vs Basalt |
| --- | ---: | ---: | ---: | --- |
| Vok default (FP4 + DFlash 2) | 1 | 1,609 | 90.3% | -0.2 points (no measurable difference, p = 0.82) |
| Basalt 0.12.0 | 1 | 1,609 | 90.5% | baseline |
| Vok default (FP4 + DFlash 2) | 32 | 6,481 | 88.6% | -0.56 points (p = 0.04; mostly MMLU-Pro) |
| Vok `--exact --drafts 0` | 32 | 6,481 | 89.1% | 0.0 points (p = 1.00; 8 to 29 times slower) |
| Basalt 0.12.0 | 32 | 6,481 | 89.1% | baseline |

**What to do with this:**

- **For daily chat and coding agents, keep the default.** At 1 user there is no measurable difference. At 32 users the 0.56-point gap is small and sits mostly in MMLU-Pro (81.7% vs 83.3% with `--exact`); coding, tool calling, and 30K-token needle recall (100%) stay close.
- **Pass `--exact` only when you need FP32 accumulation over speed.** `--exact` (with `--drafts 0`) matches Basalt's 89.1% at 32 users, but runs about 8 to 10 times slower on short prompts and 29 times slower on 30K-token prompts because it turns off FP4 Tensor Core batching and FP8/FP16 attention fast paths.

## Trade-offs and current limits

- **One-user JSON is slower than in 0.6.6:** it dropped from 628 tok/s in 0.6.6 to 598 tok/s in 0.6.7.
- **Long prompts wait longer under full load:** with many short requests running on the same RTX 5090, a prompt of about 7,200 tokens waited 6 to 7 seconds for its first word in 0.6.7 (3 to 4 seconds in 0.6.6), while short requests dropped from about 3 seconds to about 1 second.
- **Outputs can shift across versions and batch sizes:** the same prompt at `temperature=0` can pick a different tied token across releases or batch sizes. Pass `--exact --kv 16 --drafts 0` when you need a strict FP32 reference mode.
- **Text only:** this package omits the vision tower and does not read images.

## How it was measured and how to reproduce

Each VokBench speed row is the middle run of three full-suite runs in a row, each on a fresh server with an empty KV cache, using the [public endpoint suite](https://github.com/vok-sh/vok/tree/main/bench/ai/endpoint) (thinking off, 32K context, 50 to 200 prompt tokens). See [How we measure](https://bench.vok.sh/how-we-measure).

Run the same benchmark against any OpenAI-compatible server on your own card (the first run downloads about 60 MB of tools):

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --suite full --concs 1 --no-thinking
```

To publish your run to [VokBench](https://bench.vok.sh), sign in once with GitHub and add `--submit`:

```sh
vok bench login
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --submit
```

If something fails or your speed is far from the tables above, [open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor`, `vok llm devices`, and the exact command you ran.
