---
description: What a computer with 32 GB of VRAM, 64 GB of RAM and a PCIe 5.0 SSD can run, measured on one, with the commands, the limits and the cases where another engine is the better choice.
---
# Local AI on 32 GB of VRAM, 64 GB of RAM and a PCIe 5.0 SSD

**Who wrote this:** we make [Vok](https://github.com/vok-sh/vok), one of the engines below. An AI agent did the runs and drafted the text. On this computer our engine loses the 95B row by a wide margin, and [Basalt](https://github.com/jesdga95/basalt) has beaten it on Qwen4 on another 5090. Both are in the tables.

**What we measured:** one desktop, rented, on 2026-12-31. RTX 5090 limited to 450 W on PCIe 5.0 x16, Ryzen 7 9800X3D, 64 GB of RAM capped at 57.8 GiB by the rental host's memory limit (leaving the rest for the host OS), Samsung 9100 PRO. Each speed links to its run.

**Short answer**

- **Models up to about 35B are fast.** On short prompts with speculative decoding on, they answer at 200 to 600 tokens per second on chat and prose (higher on code) and read a 20,000-token prompt in 1 to 2 seconds.
- **A 95B mixture-of-experts (MoE) model is good too, in the right engine.** With [Strata](https://github.com/Niko1221/Strata) it reached 292 tok/s in chat. With ours it reached 78.
- **DeepSeek V4.1 Flash runs in 2 bits, from the SSD, at about 30 tok/s.** That is what others report. We have not run it on 64 GB.
- **After that, speed is not the limit.** Prompt reading, quality at 2 to 4 bits, and a safe place for the agent's commands are.

## The table

One user. Speeds are tokens per second for chat / prose / code.

| Model | Good for | Engine | Where its bytes lie | Speed | First token | A 20K prompt |
| --- | --- | --- | --- | --- | ---: | ---: |
| **Qwen4-35B-A3B** 4-bit | Coding agents, daily use | Vok 0.6.6 [(A)](#commands) | 22 GiB VRAM, 11.5 GB table in RAM | [577](https://bench.vok.sh/runs/run-01a2cafb14c2cae353cd) / [521](https://bench.vok.sh/runs/run-01a2cafb14c6197c6b68) / [857](https://bench.vok.sh/runs/run-01a2cafb14cb14029b92) | 14 ms | 0.6 s |
| | | llama.cpp b13850 [(B)](#commands) | 25 GiB VRAM, table on the SSD | [299](https://bench.vok.sh/runs/run-01a2cafb25e55fc18b7b) / [310](https://bench.vok.sh/runs/run-01a2cafb25e94cc66ce8) / [349](https://bench.vok.sh/runs/run-01a2cafb25ee92a66855) | 127 ms | 2.2 s |
| | | Basalt (another 5090) | 22.9 GiB VRAM, NVFP4 | [613](https://bench.vok.sh/runs/lab-q4-5090-20261223-basalt-solo-conv) / [617](https://bench.vok.sh/runs/lab-q4-5090-20261223-basalt-solo-prose) / — | 150 ms | — |
| | | seppia 0.8.6 (another 5090) | 25.0 GiB VRAM, UD-IQ4_XS | [535](https://bench.vok.sh/runs/lab-q4-5090-20261229-seppia-solo-conv) / [558](https://bench.vok.sh/runs/lab-q4-5090-20261229-seppia-solo-prose) / — | 63 ms | — |
| **Muse-Glimmer-1.5-30B** 4-bit | Chat and code, text only | Vok, development build¹ [(C)](#commands) | 18 GiB VRAM | [215](https://bench.vok.sh/runs/run-01a2cafb1a6fd740e41e) / [245](https://bench.vok.sh/runs/run-01a2cafb1a7282c69eea) / [523](https://bench.vok.sh/runs/run-01a2cafb1a758ca12cb7) | 21 ms | 1.4 s |
| | | Basalt 0.12.0 (another 5090)² | NVFP4, an 18 GiB file | 271 / 304 / 515 | 48 ms | — |
| **NemoChonk Nano 95B** 4-bit | The largest that needs no SSD reads | **Strata 0.2.47** [(D)](#commands) | 31 GiB VRAM, up to 42 GiB RAM | [**292**](https://bench.vok.sh/runs/run-01a2cafb0336e93de799) / [**280**](https://bench.vok.sh/runs/run-01a2cafb033847f54c44) / [**327**](https://bench.vok.sh/runs/run-01a2cafb033bce0cf8e4) | 172 ms | 2.1 s |
| | | Vok, development build¹ [(E)](#commands) | 27 GiB VRAM, 26 GiB RAM | [78](https://bench.vok.sh/runs/run-01a2caadbf0a72f389e2) / [112](https://bench.vok.sh/runs/run-01a2caadbf0c27e519b8) / [96](https://bench.vok.sh/runs/run-01a2caadbf0e83a9d48d) | 354 ms | 8.2 s |
| | | llama.cpp b13850 [(F)](#commands) | 30 GiB VRAM, the rest in RAM | [68](https://bench.vok.sh/runs/run-01a2cafb3223249978ad) / [59](https://bench.vok.sh/runs/run-01a2cafb3225b44c073a) (72 without drafter) / [73](https://bench.vok.sh/runs/run-01a2cafb3228d89dabad) | 465 ms | 27 s |

¹ A build made between 0.6.6 and 0.6.7. Install Vok 0.6.7 or later: 0.6.6 answers Muse requests that begin alike one at a time. In our release test, 0.6.7 gave 1,945 tok/s for Muse with 32 users on another RTX 5090.

² Three rounds on 2026-12-31 on the 5090 of [Many agents at once](#many-agents-at-once), using Basalt's best measured setting at each user count (`--spec 16` at 1–4 users; `--max-running 64 --spec 0` at 32 users). These runs are not on VokBench yet, so they have no links.

**Not measured by us.** These are the numbers of [Magnitude's makers](https://magnitude.dev/benchmarks) for their own engine on a 5090 with 64 GB and a PCIe 5.0 SSD, read on 2026-12-31. The last column is `20,000 / prompt reading`, rounded to seconds:

| Model, 2-bit file | File | Speed | Prompt reading | A 20K prompt, by arithmetic |
| --- | ---: | ---: | ---: | ---: |
| Qwen3.8 Flash Next | 66 GB | 179 tok/s | 3,605 tok/s | 6 s |
| DeepSeek V4.1 Flash | 249 GB | 31 tok/s | 578 tok/s | 35 s |
| GLM 5.3 Flash | 102 GB | 10 tok/s | 392 tok/s | 51 s |

### Read this before you compare

- **How:** three rounds, each on a fresh server. We show one whole round, the middle one, not the best of each column. Temperature and prompts come from the [public suite](https://github.com/vok-sh/vok/tree/main/bench/ai/endpoint). Thinking is off, the context limit is 32K.
- **Speculative decoding is on**, except where a note says otherwise. That is why code is faster than prose. Expect the prose number for ordinary text.
- **Short prompts.** The speeds are for 384 tokens after a prompt of 50 to 200 tokens. We did not measure the speed deep in a long context. It will be lower.
- **The weights differ.** Vok ran NVFP4 or MXFP4, llama.cpp ran `UD-Q4_K_XL`, Strata ran its own 4.02-bit pack. The suite asks three questions with one right answer. It does not measure quality.
- **20K prompt:** 19,000 to 22,000 tokens, of which up to 2,700 were already in the cache. We timed these locally on the same rented 5090 right after the short-prompt runs; they were not submitted to VokBench, so they have no run links.
- **Other engines on Qwen4 (another 5090):** the Basalt (2026-12-23) and seppia 0.8.6 (2026-12-29) rows above ran on another 5090 without a code or 20K-prompt run. On another 5090, Strata 0.2.39 also reached [440](https://bench.vok.sh/runs/lab-q4-5090-20261223-strata-solo-conv) chat and [451](https://bench.vok.sh/runs/lab-q4-5090-20261223-strata-solo-prose) prose (2026-12-23).
- **What failed:** Strata 0.2.47 did not start with the `UD-Q4_K_XL` file of Qwen4 (`hc_attn_up.weight is not a resident BF16 tensor`). We tried once, and we did not try its own Qwen4 packs. In llama.cpp the drafter made NemoChonk prose slower: 59 with it, 72 without (timed locally on the same rented 5090, not submitted to VokBench).

## What fits where

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../images/local-ai-32gb-dark.svg">
  <img src="../images/local-ai-32gb-light.svg" alt="Muse-Glimmer 30B: 20 GB, all in VRAM. Qwen4-35B: 24 GB in VRAM and 11.5 GB in RAM. NemoChonk 95B: 28 GB in VRAM and 27.6 GB in RAM. DeepSeek V4.1 Flash, 2-bit: at most 32 GB in VRAM, about 50 GB in RAM, at least 167 GB on the SSD." width="880">
</picture>

```text
Size of the model file, with its drafter:
├─ up to about 26 GB ............ all in VRAM. Any engine is fast. Choose by features.
├─ a MoE up to about 75 GB ...... VRAM + RAM. The engine matters most here.
├─ a MoE of 75 to 260 GB ........ VRAM + RAM + SSD. Magnitude or Strata. 10 to 40 tok/s,
│                                 and long prompts are slow. Best for work that can wait.
└─ a dense model over 28 GB ..... do not. Every token reads all of it over PCIe.
```

The limits are for this computer: 32 GB minus the conversation, and 64 GB minus the system. A MoE model works outside VRAM because one token uses only a few of its experts.

**The 95B question.** Opinions differ. On Hacker News, [one user with a 3090 and 64 GB](https://news.ycombinator.com/item?id=51048921) wrote "I've found Mistral 5 Nano better then either of these" about Qwen4 and Muse. [Another](https://news.ycombinator.com/item?id=51050124) wrote that it "just starts parallel reading "all the files" and is at 90% context use before it even had a chance to "reason" about anything". The second one ran 2-bit files, the first one 4-bit. Try it on your own repository before you buy RAM for it.

**DeepSeek V4.1 Flash.** Our only runs had [249 GB of RAM](https://bench.vok.sh/runs/run-01a275195e38d84024cc) (51 tok/s), so they say nothing about 64 GB. Reports for 64 GB:

- @casper_hansen_ (replying on X), one 3090: "deepseek v4.1 flash 2.25bpw just improved from 20 to 30 tokens/s on my 1x 3090 with 64gb ram. that's with 1200 tokens/s prefill."
- [A Windows fork of Strata](https://bench.vok.sh/runs/cur-st-dsv41-5090win-iq2xs), one 5090: 38.8 tok/s.
- Magnitude's makers: 31 tok/s on a 5090, 15 on a 3090 with a PCIe 4.0 SSD.

**Pictures, video, voice, 3D.** Image, video, audio and 3D models run on a 32 GB card too (for example in ComfyUI). We have no public measured run of them on this computer, so we give no speeds. Plan to stop the language model first: Qwen4 or NemoChonk leaves too little VRAM for a video model.

## Why 64 GB, and when the SSD matters

**RAM.** NemoChonk is the reason for 64 GB. Vok pinned 26 GiB of experts. Strata allowed itself 42 GiB and was faster. With the file cache, the peak of all engines was 55 to 57 GiB of our 57.8, and nothing ran out of memory. A browser and an IDE beside it will be tight. For Qwen4 alone, 32 GB is enough.

**SSD.** It depends on the model:

| Start of the server, in seconds | File not in RAM | File already in RAM |
| --- | ---: | ---: |
| Qwen4, llama.cpp | 5 | 3 |
| Qwen4, Vok 0.6.6 | 9 | 7 |
| NemoChonk, llama.cpp | 8 | 5 |
| NemoChonk, Strata, to the first answer | 16 | not measured |
| NemoChonk, Vok | 19 | 21 |

The clock has steps of one second; we timed these starts and SSD reads locally on the rented 5090 (not submitted to VokBench). Strata's 16 s includes its first answer because its launcher reports readiness after that reply. The very first start of a model took Vok longer, 20 to 55 seconds.

- **For a model that fits in VRAM and RAM, PCIe 5.0 saves a few seconds per start.** The SSD gave 14 GB/s in a plain read. The engines took 9 to 11 GB/s at most, and spent much of the start on other work. A good PCIe 4.0 SSD is fine.
- **For a model that is read from the SSD while it answers, the SSD is part of the speed.** Magnitude's makers report 31 tok/s with a 5090 and PCIe 5.0, and 15 with a 3090 and PCIe 4.0. The card differs too, so this is not a pure SSD test. Their [FAQ](https://github.com/magnitudedev/magnitude#faq) says that this only reads, so it does not wear the flash.
- **Kept conversations.** An engine can write a conversation to the SSD and continue it after a restart. Qwen4 in Vok (development build, middle of three, timed locally on the rented 5090 and not submitted to VokBench):

| Conversation | Size on the SSD | Read again from the start | Continued from the SSD | Still in VRAM |
| ---: | ---: | ---: | ---: | ---: |
| 28,049 tokens | 0.4 GB | 0.86 s | 0.11 s | 0.01 s |
| 88,057 tokens | 1.1 GB | 2.9 s | 0.24 s | 0.01 s |

For a model that reads 30,000 tokens per second this saves little. It matters for the slow readers: 88,000 tokens at 578 tok/s is two and a half minutes. llama.cpp has this as [`--cache-disk`](https://github.com/ggml-org/llama.cpp/tree/master/tools/server) (experimental). seppia and Strata describe an SSD level too.

## Parts: what matters, what does not

| Card | VRAM | Memory speed | Link | Qwen4, Magnitude's makers |
| --- | ---: | ---: | --- | ---: |
| RTX 3090 | 24 GB | 936 GB/s | PCIe 4.0 x16 | 277 tok/s |
| RTX 4090 | 24 GB | 1,008 GB/s | PCIe 4.0 x16 | no number |
| RTX 5090 | 32 GB | 1,792 GB/s | PCIe 5.0 x16 | 710 tok/s |

- **PCIe lanes: only when the model does not fit.** Experts in RAM reach the GPU over the link: at most 63 GB/s on PCIe 5.0 x16, half of that on x8 or on PCIe 4.0. A model that is all in VRAM hardly uses it.
- **Check which M.2 slot takes lanes from the GPU.** On some AM5 boards a second SSD puts the GPU at x8. [An example](https://rog-forum.asus.com/t5/amd-800-series/strix-x870e-e-gaming-wifi-m-2-gen-5-and-pcie-lane-sharing/td-p/1070664). See the real width under load:
  `nvidia-smi --query-gpu=pcie.link.gen.current,pcie.link.width.current --format=csv`
- **Two RAM sticks, not four.** AMD specifies DDR5-5600 for two sticks on the 9800X3D and [DDR5-3600 for four](https://www.amd.com/en/products/processors/desktops/ryzen/9000-series/amd-ryzen-7-9800x3d.html). Buy 2 × 32 GB, or 2 × 48 GB if you want room.
- **Power limit: lower it.** [One measured test](https://zenn.dev/holy_fox/articles/572083c130ce46?locale=en) of a 5090 found the same one-user speed at 575, 450 and 400 W for a 35B MoE model (226 tok/s), 5% less for a dense 31B at 400 W, and 8% slower prompt reading. `sudo nvidia-smi -pl 450`
- **Two 3090s** give 48 GB. Then a 30B model at higher precision fits. The 4-bit NemoChonk at 55.6 GB still does not.
- **Unified memory (DGX Spark, Mac)** is the other way round. In Magnitude's table a DGX Spark with 128 GB runs DeepSeek V4.1 Flash at 46 tok/s, faster than the 5090 computer at 31, and Qwen4 at 162 against 710. Buy it for large models, not for small fast ones.
- **AMD and Intel cards:** llama.cpp, Strata and Magnitude run on both. Vok runs on AMD, [not on Intel Arc yet](https://github.com/vok-sh/vok/issues/14). Basalt and seppia need NVIDIA. We have no run on a 32 GB card of another maker.

**Do not buy**

- a PCIe 5.0 SSD for models that fit in VRAM and RAM
- 128 GB as four sticks, if speed from RAM is the reason
- a second GPU for a slot with four lanes, if you plan to keep experts in RAM
- anything for a tok/s number that does not name the prompt length, the drafter, the number format and the RAM

We leave out prices. They change faster than this page.

## Which engine

| Take | When |
| --- | --- |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | You want any model, any card, GGUF files, and the largest community. It started fastest here. `--fit` places the model by itself. |
| [Strata](https://github.com/Niko1221/Strata) | The model is larger than your VRAM. It was the fastest here with the 95B. NVIDIA, AMD, Intel, Apple. MIT. |
| [Magnitude](https://github.com/magnitudedev/magnitude) | The model is larger than VRAM and RAM together. All makers' cards. Apache-2.0. |
| [Basalt](https://github.com/jesdga95/basalt) | One user, a 50-series card, and a model that it supports. Faster than Vok on Qwen4 and Muse chat and prose in our own runs. MIT. |
| [seppia](https://github.com/sfumato-ai/seppia) | One user on a 30, 40 or 50-series card. Source-available (BUSL-1.1), paid from $1M of revenue. |
| [ExLlamaV3](https://github.com/turboderp-org/exllamav3) | You want EXL3 files at any bit width, with TabbyAPI. |
| [vLLM](https://github.com/vllm-project/vllm) | You serve many users, or need a new model on its first day. Best when all of it fits in VRAM. |
| [Vok](https://github.com/vok-sh/vok) | Models that fit in VRAM (or Qwen4 with its table in RAM), especially with several concurrent requests (see [Many agents at once](#many-agents-at-once)). Single binary, OpenAI and Anthropic APIs, Apache-2.0. **Not** for one user with the 95B: Strata's one user gets 292 tok/s, more than [eight users of Vok together](https://bench.vok.sh/runs/run-01a2cafab95b89644cd3) (267). |

[How the many-user numbers compare on Qwen4](https://bench.vok.sh/guides/run-qwen4-35b-a3b-locally), with the rows that Vok loses.

## Many agents at once

One user is not the whole picture if several agents query the same server at once. On another RTX 5090 computer (600 W power limit), with **Muse-Glimmer-1.5-30B** (4-bit, 32K context, DFlash 2 drafter) serving 32 concurrent users:

| Engine | Throughput (32 users) | Date |
| --- | ---: | --- |
| Vok, development build¹ | [1,927 tok/s](https://bench.vok.sh/runs/run-01a2ca7e8e22fb7d7c5f) | 2026-12-31 |
| Basalt 0.12.0 | 1,816 tok/s² | 2026-12-31 |
| vLLM 0.35.0 | [1,065 tok/s](https://bench.vok.sh/runs/run-01a28f83e1c80ae8c9af) | 2026-12-19 |
| llama.cpp b13522 | [425 tok/s](https://bench.vok.sh/runs/run-01a28f6cb301119a9dc4) | 2026-12-19 |

The lead over Basalt is 6% with 32 users (1,927 against 1,816, with Basalt at 64 slots and speculation off). With 4 users Basalt is faster: 746 tok/s against 631. Its 0.10.0 gave [1,166](https://bench.vok.sh/runs/run-01a29959379e19bbfb38) with 32 users ten days earlier, so check the newest versions yourself. The vLLM and llama.cpp runs are older, and newer versions of them can be faster too.

For 32 to 256 concurrent users across RTX 3090, RTX 4090, and RTX 5090 — including the 2027-01-01 24 GB 32-user runs (Vok 0.6.8 pre-release: 1,849 tok/s on RTX 4090, 1,347 tok/s on RTX 3090), slot/KV sizing, and every engine's exact command — see [Many Users or Agents at Once on One GPU](./many-users.md).

## Agents: the sandbox

At 500 tok/s the model writes a command faster than most sandboxes start. "My bottleneck now is sandboxing and fast VMs, not tokens/sec", [wrote @TheAhmadOsman](https://x.com/TheAhmadOsman/status/2138354071971213407), whose post this page answers.

The "Our test" sandbox times below are from another computer, not the rented 5090 desktop.

Time to start, run one command and end:

| Sandbox | Our test | [AgentConnect's test](https://www.agentconnect.md/blog/agent-sandbox-microvm-benchmarks/) | What it is |
| --- | ---: | ---: | --- |
| None | 0.5 ms | 41 ms | |
| [bubblewrap](https://github.com/containers/bubblewrap) | 8 ms | 43 ms | Linux namespaces. Shares your kernel. |
| Container | 240 to 750 ms (Podman) | 422 ms (Docker) | The same, with an image and limits. |
| [gVisor](https://gvisor.dev) | 260 to 400 ms (in Podman) | 491 ms | A second kernel in user space. |
| [Firecracker](https://firecracker-microvm.github.io), boot | 170 to 210 ms | 716 ms | A small virtual machine. |
| Firecracker, from a snapshot | 20 to 32 ms | not tested | The same, already booted. |

We timed `/bin/true` locally (not submitted to VokBench) 30 to 50 times in each of two rounds on 2026-12-31, on a Ryzen AI Max+ 395 that was busy with other work. The table gives the middle value of each round, so a quiet computer will be faster. Podman 4.9.3 with crun and Alpine, gVisor release-20261231.0, Firecracker 1.19.0 with one CPU, 256 MB and a guest that only prints one line. A real guest boots slower. AgentConnect sells sandboxes, and its test ran inside a virtual machine, on an older Xeon.

**What to take**

- **Your own agent on your own code:** bubblewrap or a rootless container. The risk is a wrong `rm` or a leaked key, not a kernel exploit. Do not mount your home folder. Give no network, or only the hosts it needs.
- **Code from strangers:** gVisor or a virtual machine. On Hacker News, [tptacek](https://news.ycombinator.com/item?id=51028083) put the line here: "For your own workloads, no. For multitenant workloads coming from your partners and customers, yes."
- **Many short runs in a VM:** boot once, take a snapshot, and restore it for each task.
- **Keep one sandbox per task, not per command.** Then the start time stops mattering.

A start with bubblewrap: no network, no home folder, only the project can be written.

```sh
bwrap --unshare-all --die-with-parent --new-session --clearenv --setenv PATH /usr/bin \
  --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib64 /lib64 \
  --proc /proc --dev /dev --tmpfs /tmp --bind "$PWD" /work --chdir /work \
  /bin/bash -c 'ls; touch /usr/x'
```

It lists your project, and the `touch` fails: `Read-only file system`.

<!-- vok-agent-sandbox: place for the sandbox of Vok's own agent, when a release has it working. -->

## Commands

Download sizes: A 35 GB, B 37 GB, C 20 GB, D 51 GB, E 56 GB, F 57 GB.

```sh
# Vok, for A, C and E (Linux, macOS; Windows: https://vok.sh/install)
curl -fsSL https://vok.sh/install | sh -s -- --profile ai

# A  Qwen4-35B-A3B
vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --port 8000 --slots 1 --context 32768 --kv 8
# C  Muse-Glimmer-1.5-30B
vok serve vok-sh/Muse-Glimmer-1.5-30B-Vok --port 8000 --slots 1 --context 32768 --kv 8
# E  NemoChonk Nano 95B
vok serve vok-sh/NemoChonk-Nano-95B-A7B-Vok --port 8000 --slots 1 --context 32768 --kv 8

# D  NemoChonk Nano 95B in Strata (install: https://github.com/Niko1221/Strata#install)
strata launch --family nemochonk --model ultra --context 32k --vision off --mtp on

# llama.cpp, for B and F (install llama-server: https://github.com/ggml-org/llama.cpp/releases;
# install hf CLI: https://huggingface.co/docs/huggingface_hub/guides/cli)

# B  Qwen4 in llama.cpp (download both shards, then start on port 8000)
hf download unsloth/Qwen4-35B-A3B-GGUF \
  --include "UD-Q4_K_XL/Qwen4-35B-A3B-UD-Q4_K_XL-*-of-00002.gguf" --local-dir .
llama-server -m UD-Q4_K_XL/Qwen4-35B-A3B-UD-Q4_K_XL-00001-of-00002.gguf --port 8000 --no-mmproj -c 32768 -np 1 \
  --load-mode mmap --lazy-mode on -ot per_layer_token_embd=CPU --reasoning off \
  --spec-type draft-mtp --spec-draft-n-max 2

# F  NemoChonk in llama.cpp (download both shards and the MTP drafter, then start on port 8000)
hf download unsloth/NemoChonk-Nano-95B-A7B-Preview-GGUF \
  --include "UD-Q4_K_XL/NemoChonk-Nano-95B-A7B-Preview-UD-Q4_K_XL-*-of-00002.gguf" \
  --include "mtp-NemoChonk-Nano-95B-A7B-Preview-Q8_0.gguf" --local-dir .
llama-server -m UD-Q4_K_XL/NemoChonk-Nano-95B-A7B-Preview-UD-Q4_K_XL-00001-of-00002.gguf \
  -md mtp-NemoChonk-Nano-95B-A7B-Preview-Q8_0.gguf --port 8000 --no-mmproj -c 32768 -np 1 \
  --spec-type draft-mtp --spec-draft-n-max 2
```

For daily use take out `--slots 1 --context 32768`. They are there to make the runs equal. In Vok, Qwen4 with a 131,072-token limit was as fast and used 1 GiB more VRAM.

## Reproduce this

The same test works with any server that speaks the OpenAI chat protocol. You need Vok only as the program that asks the questions. The first run downloads about 60 MB of tools.

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000 --suite full --concs 1 --no-thinking
```

To publish your run on [VokBench](https://bench.vok.sh), sign in once with GitHub (`vok bench login`) and add `--submit`. Runs of other engines are welcome, also where they beat ours. [How we measure](https://bench.vok.sh/how-we-measure).

**It fails, or your number is far from ours?** [Open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor` and `vok llm devices`, and the command. If a number about another engine is wrong or old, open one too. We correct it here with the date.

---

Last checked 2026-12-31. If this saved you an evening, a run from your own card would help the next reader most.
