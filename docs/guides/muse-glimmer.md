---
description: Run Muse-Glimmer-1.5-30B on one RTX 5090 with Vok 0.6.7, from first install and browser chat to serving 32 coding agents at once, with measured speeds, quality scores, and exact commands.
---
# Run Muse-Glimmer-1.5-30B on one RTX 5090

**Who wrote this:** we make [Vok](https://github.com/vok-sh/vok), one of the engines in the tables below. Where another engine is faster, where Vok 0.6.7 is slower than 0.6.6, or where Vok scores lower on quality, we say so.

**Who should use this:** for one user, Basalt 0.12.0 is faster across chat, prose, code, and JSON. From 8 users upward, Vok leads.

This guide starts with a beginner path: install Vok, run one command, open the browser page, and connect a coding agent. The second half covers serving up to 32 agents at once, memory and context sizing, tools and APIs, measured speeds, answer quality, and how to reproduce every number.

For hardware choices, PCIe lanes, RAM and SSD sizing, larger models, and agent sandboxes, see [Local AI on 32 GB of VRAM, 64 GB of RAM and a PCIe 5.0 SSD](./local-ai-32gb.md). For 64 to 256 concurrent users, slot/KV sizing across RTX 3090, 4090, and 5090, and side-by-side commands for every engine, see [Many Users or Agents at Once on One GPU](./many-users.md). For the full cross-engine comparison on this model (including Basalt, llama.cpp, vLLM, and Mac setups), see the [Muse-Glimmer-1.5-30B guide on VokBench](https://bench.vok.sh/guides/run-muse-glimmer-1.5-30b-locally).

## Start here (one user)

### 1. Install Vok and check your GPU

Install Vok with the AI profile:

```sh
# Linux (x86-64, ARM64) and macOS (Apple Silicon, Intel)
curl -fsSL https://vok.sh/install | sh -s -- --profile ai
```

After the Linux or macOS install finishes, open a new terminal or reload your shell (`source ~/.bashrc`, or `source ~/.zshrc` on zsh) so `vok` is on your `PATH`.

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

Start a local server on port 8000 (4 slots by default; pass `--slots 1` to cap peak VRAM at 18.3 GiB for one user):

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

To serve up to 32 coding agents at the same time on one 32 GB RTX 5090, raise `--slots` from the default 4 to 32 and set `--rows 1024` so the work buffer leaves enough VRAM for the shared KV cache:

```sh
vok serve glimmer=vok-sh/Muse-Glimmer-1.5-30B-Vok \
  --device gpu:0 --port 8000 --slots 32 --context 32768 --rows 1024 --kv 8 --draft block --drafts 127
```

Here is what each flag does:

- `glimmer=...` gives the model a short alias for API calls. Omit it to pass `"model": "vok-sh/Muse-Glimmer-1.5-30B-Vok"`.
- `--device gpu:0` pins the model to the first GPU.
- `--slots 32` allows up to 32 active requests at once (default is 4; use `--slots 1` for a single-user server at 18.3 GiB peak VRAM).
- `--context 32768` caps each conversation at 32,768 tokens.
- `--rows 1024` caps the batch work buffer so the shared KV pool fits on a 32 GB card.
- `--kv 8` stores the KV cache in 8-bit FP8.
- `--draft block --drafts 127` turns on the bundled DFlash 2 block drafter and reuses repeated spans from the prompt. Pass `--drafts 0` to turn drafting off.

Watch live throughput, active slots, and KV pool usage in your terminal:

```sh
vok monitor --url http://127.0.0.1:8000
```

To run several coding agents in separate project folders or git worktrees at once, Vok includes `vok crew` (preview). Run `vok crew init` in your project (its first run downloads about 11 MiB for `@vok/ai-crew`), and see [A crew of coding agents](./crew.md) for the full workflow.

## Memory and context

All slots share one paged KV pool (`455,200` tokens held in the shared 8-bit KV cache on a 32 GB RTX 5090 with the 32-slot command above; peak VRAM is 28.3 GiB). `--context 32768` is a per-request cap, not a per-slot reservation, so short requests do not waste memory reserved for idle slots.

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

Tool calls work through the OpenAI and Anthropic tool schemas. Logit-shaping options (`response_format` grammar, repetition penalties, `logit_bias`, and `logprobs`) turn off speculative drafting for that request.

## Speed on one RTX 5090

All numbers below are medians on one RTX 5090 (32K context, DFlash 2 drafter, FP8/Q8 KV cache, thinking off). Vok rows below use the linked [VokBench](https://bench.vok.sh/llm?model=muse-glimmer-1.5-30b&gpu=nvidia-geforce-rtx-5090) pre-release runs (`e76763f1a3`); the Vok 0.6.7 release medians agree within 1%.

### One user

Short prompts (50 to 200 tokens), 384 output tokens, tokens per second. Each linked number opens its VokBench run.

| Engine (version, date) | Quant | Chat | Prose | Code | JSON |
| --- | --- | ---: | ---: | ---: | ---: |
| Vok 0.6.7 pre-release (`e76763f1a3`, 2026-12-31) | NVFP4 | [218](https://bench.vok.sh/runs/run-01a2ca669e51cf844d97) | [238](https://bench.vok.sh/runs/run-01a2ca669e53591756ef) | [507](https://bench.vok.sh/runs/run-01a2ca669e55aaa383b4) | [598](https://bench.vok.sh/runs/run-01a2ca669e57aa724615) |
| Basalt 0.12.0 (2026-12-31, no public run yet) | NVFP4 | 271 | 304 | 515 | 664 |
| Basalt 0.10.0 (2026-12-21) | NVFP4 | [262](https://bench.vok.sh/runs/run-01a299593793e550fb97) | [228](https://bench.vok.sh/runs/run-01a2995937957247cf03) | [403](https://bench.vok.sh/runs/run-01a29959379686883c77) | [514](https://bench.vok.sh/runs/run-01a29959379716a0aa24) |
| vLLM 0.35.0+pr75696.9a768a0 (2026-12-19) | NVFP4 | [129](https://bench.vok.sh/runs/run-01a28f83e1bed6731cc1) | [142](https://bench.vok.sh/runs/run-01a28f83e1c008cf3336) | [484](https://bench.vok.sh/runs/run-01a28f83e1c1fcabd236) | [538](https://bench.vok.sh/runs/run-01a28f83e1c2af69ef70) |
| llama.cpp b13522 (2026-12-19) | Q4_K | [201](https://bench.vok.sh/runs/run-01a28f6cb2f7698cab89) | [125](https://bench.vok.sh/runs/run-01a28f6cb2f9703f796c) | [374](https://bench.vok.sh/runs/run-01a28f6cb2faa88e1829) | [479](https://bench.vok.sh/runs/run-01a28f6cb2fc9ea91fe2) |

For one user, **Basalt 0.12.0 is faster than Vok in all four columns** (and Basalt 0.10.0 on VokBench is also faster on chat: 262 vs 218).

### Many users at once (4 to 32 users)

Total tokens per second across all users, 256 output tokens per user:

| Engine (version, date) | Quant | 4 users | 8 users | 16 users | 32 users |
| --- | --- | ---: | ---: | ---: | ---: |
| Vok 0.6.7 pre-release (`e76763f1a3`, 2026-12-31) | NVFP4 | [631](https://bench.vok.sh/runs/run-01a2ca7e8e1a15f101c3) | [1,064](https://bench.vok.sh/runs/run-01a2ca7e8e1da2c184fd) | [1,511](https://bench.vok.sh/runs/run-01a2ca7e8e2073e59f39) | [1,927](https://bench.vok.sh/runs/run-01a2ca7e8e22fb7d7c5f) |
| Basalt 0.12.0 (2026-12-31, best setting, no public run yet) | NVFP4 | 746 | 981 | 1,209 | 1,816 |
| Basalt 0.10.0 (2026-12-21) | NVFP4 | [504](https://bench.vok.sh/runs/run-01a29959379baa21797a) | [603](https://bench.vok.sh/runs/run-01a29959379c961aaf09) | [894](https://bench.vok.sh/runs/run-01a29959379d3424277d) | [1,166](https://bench.vok.sh/runs/run-01a29959379e19bbfb38) |
| vLLM 0.35.0+pr75696.9a768a0 (2026-12-19) | NVFP4 | [546](https://bench.vok.sh/runs/run-01a28f83e1c56274d596) | [735](https://bench.vok.sh/runs/run-01a28f83e1c719f2cea8) | [939](https://bench.vok.sh/runs/run-01a28f83e1c8d3706b1d) | [1,065](https://bench.vok.sh/runs/run-01a28f83e1c80ae8c9af) |
| llama.cpp b13522 (2026-12-19) | Q4_K | [299](https://bench.vok.sh/runs/run-01a28f6cb2fef594226c) | [372](https://bench.vok.sh/runs/run-01a28f6cb2ffea8d6ead) | [406](https://bench.vok.sh/runs/run-01a28f6cb30000b6361d) | [425](https://bench.vok.sh/runs/run-01a28f6cb301119a9dc4) |

With 4 users, Basalt 0.12.0 is faster than Vok (746 vs 631). From 8 users upward, Vok leads against Basalt 0.12.0's best measured setting at each size: by 8% at 8 users (1,064 vs 981), 25% at 16 users (1,511 vs 1,209), and 6% at 32 users (1,927 vs 1,816). On Vok, median first-token latency and per-user speed were 47 ms (158 tok/s) at 4 users, 93 ms (133 tok/s) at 8 users, 286 ms (94.4 tok/s) at 16 users, and 639 ms (60.2 tok/s) at 32 users. The vLLM and llama.cpp runs are from 2026-12-19; newer versions can be faster.

**Numbers with no public VokBench run yet (and exact server commands):**

- **Basalt 0.12.0 (tables above):** medians of 3 local runs (`jesdga/Muse-Glimmer-1.5-Basalt`), taking the fastest measured setting at each user count — `basalt serve Muse-Glimmer-1.5-30B-NVFP4.basalt --kv int8 --max-context 32768 --host 127.0.0.1 --port 8000` with `--max-running 64 --spec 16` at 1 and 4 users (746 at 4), `--max-running 32 --spec 16` at 8 users (981), and `--max-running 64 --spec 0` from 16 users upward (4/8/16/32/64 = 375/689/1,209/1,816/2,043; see the [VokBench Muse-Glimmer guide](https://bench.vok.sh/guides/run-muse-glimmer-1.5-30b-locally)).
- **Vok 0.6.6 medians (comparison with 0.6.7):** 32 users 221 tok/s, 1-user prose 191, code 413, JSON 628 tok/s (so 0.6.7 is faster on 32 users, prose, and code, but slower on 1-user JSON at 598 tok/s), run with `vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok --device gpu:0 --host 127.0.0.1 --port 8000 --slots 32 --context 32768 --kv 8`.
- **7,200-token prompt wait under full load:** with many short requests running, a prompt of about 7,200 tokens waited 6 to 7 s for its first word in 0.6.7 vs 3 to 4 s in 0.6.6 (while short requests dropped from ~3 s to ~1 s), run with `vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok --device gpu:0 --host 127.0.0.1 --port 8000 --slots 32 --context 65536 --kv 8`.

## Answer quality

We scored Vok and Basalt 0.12.0 on the same frozen 9-suite prompt set (`temperature=0`, `seed=1`, `reasoning_effort="low"`, `max_tokens=4096`, 8-bit KV cache, 32K context; `needle-30k` used `max_tokens=2048` and at most 4 concurrent users). Answers were scored with `lm_eval[ifeval]` 0.4.13 and `evalplus` 0.3.1 in a sandbox, and paired differences use the two-sided exact McNemar test on shared questions. The raw quality logs are not public yet.

For 32 concurrent users we ran all 6,481 questions; for 1 user we ran a fixed 1,609-question subset of the same 9 suites so sequential evaluation finishes in practical wall time. At 1 user, Vok default scored **90.3%** (1,453/1,609) vs Basalt 0.12.0 **90.5%** (1,456/1,609; -0.2 points, exact McNemar `p = 0.82`, no measurable difference). At 32 users (`6,481` questions):

| Suite | Questions | Vok default | Vok `--exact --drafts 0` | Basalt 0.12.0 |
| --- | ---: | ---: | ---: | ---: |
| GSM8K | 1,319 | 96.8% | 96.8% | 97.0% |
| GSM8K-KO | 1,319 | 94.2% | 94.3% | 94.0% |
| HumanEval+ | 164 | 93.9% | 93.3% | 93.9% |
| IFEval | 541 | 89.8% | 90.6% | 91.3% |
| KMMLU | 900 | 78.1% | 79.6% | 79.0% |
| MBPP+ | 378 | 78.0% | 77.8% | 80.4% |
| MMLU-Pro | 1,400 | 81.7% | 83.3% | 82.4% |
| Needle-30K | 60 | 100.0% | 100.0% | 100.0% |
| Tool calling | 400 | 94.8% | 94.0% | 95.0% |
| **All suites** | **6,481** | **88.6%** (5,741) | **89.1%** (5,776) | **89.1%** (5,777) |

At 32 users, Vok default trails Basalt 0.12.0 by 0.56 points (exact McNemar `p = 0.041`), spread across MMLU-Pro (81.7% vs 82.4%), MBPP+ (78.0% vs 80.4%), IFEval (89.8% vs 91.3%) and KMMLU (78.1% vs 79.0%). Vok `--exact --drafts 0` matches Basalt (`p = 1.00`; most of what it gains over the Vok default is in MMLU-Pro, 83.3% vs 81.7%), but runs about 8 to 10 times slower on short prompts and 29 times slower on 30K-token prompts because it disables FP4 Tensor Core batching and FP8/FP16 attention fast paths. Keep the default for daily chat and coding agents; use `--exact --drafts 0` only when you need FP32 accumulation over speed.

## Trade-offs and current limits

- **One-user JSON is slower than in 0.6.6:** it dropped from 628 tok/s in 0.6.6 to 598 tok/s in 0.6.7.
- **Long prompts wait longer under full load:** a 7,200-token prompt waited 6 to 7 s in 0.6.7 vs 3 to 4 s in 0.6.6, while short requests dropped from ~3 s to ~1 s.
- **Outputs can shift across versions and batch sizes:** the same prompt at `temperature=0` can pick a different tied token across releases or batch sizes. Pass `--exact --kv 16 --drafts 0` for a strict FP32 reference mode.
- **Text only:** this package omits the vision tower and does not read images.

## How it was measured and how to reproduce

Test machine: Linux (Ubuntu 24.04, kernel 7.0.0-42-generic x86_64), one NVIDIA GeForce RTX 5090 (32 GB), NVIDIA driver 595.112.07, CUDA backend (the run logs do not record the minor CUDA toolkit version).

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
