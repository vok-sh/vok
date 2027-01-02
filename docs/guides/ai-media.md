---
description: Run local image, video, 3D, upscale, speech, and transcription models with vok ai — supported models and CLI options.
---
# Multimodal AI: image, video, 3D, and speech

Vok runs over 25 native multimodal model families in-process on your GPU (CUDA, ROCm, Metal) with **no Python, no PyTorch, and no ComfyUI**:

- **Zero Python / HTTP overhead:** tensors stay on GPU from diffusion through decoding and NVENC video encoding. A video upscale goes from the GPU tensor through NVIDIA VSR to NVENC in one process.
- **Fast weight paging:** idle model weights page to pinned host RAM and restore at the same GPU virtual addresses, so one machine can serve image, video, 3D, and speech models without cold reloads.
- **One CLI, one binary:** every model downloads on first use into `~/.local/share/vok/models` and runs offline thereafter (`vok ai models` lists all installed and available models).

## Default provider routing in `@vok/ai`

CLI commands (`vok ai image`, `vok ai video`, `vok ai speak`, `vok ai transcribe`, and `vok ai chat` without `--cloud` or a remote route) run locally on your machine. In Vok code using `@vok/ai/agent/route`, remote media and speech calls (`Agent.make`, `Agent.speech`) default to the **VokCloud AI Gateway** (`https://vok.sh`, overridable via `VOKCLOUD_URL`) when no gateway prefix (`vokcloud:`, `gizai:`, or a custom registered gateway) or Vok worker address (`MODEL@http://host:port` / `https://...`) is given; bare chat model names in `Agent.endpoint()`, `Agent.named()`, and `Agent.chat()` route to `AI_URL` (or OpenRouter when `AI_URL` is unset and `AI_API_KEY` is set) unless prefixed with a gateway or `MODEL@URL`:

- **Credential gating (no silent outbound requests):** VokCloud calls require `VOKCLOUD_TOKEN`, a saved `vok login` session (`$VOK_CONFIG`, default `~/.config/vok/credentials.json`), or a Vok Computer identity. Without credentials, `@vok/ai/netops/gateway` fails locally with `"VokCloud requires sign-in: run vok login (or set VOKCLOUD_TOKEN)."` before making any network request.
- **Vok Computer identity:** inside a Vok Computer, the Computer's built-in identity supplies VokCloud authentication automatically when `VOKCLOUD_URL` matches the Computer's server (no manual `vok login` or `VOKCLOUD_TOKEN` needed). When authenticated, prompts and attached files go to VokCloud and count against your account.
- **Routing to another server or running locally:** to keep calls off VokCloud, pass a Vok worker address (`MODEL@http://host:port`, or an OpenAI-compatible server for `Agent.chat`), register a custom gateway via `@vok/ai/netops/gateway`, or call local engines / CLI commands directly (`local:MODEL` is handled locally by hosts such as `vok ai chat` and Desk Studio, not by `Agent.make`/`Agent.speech`/`Agent.chat`, where it falls back to VokCloud or `AI_URL`/OpenRouter).
- **Role environment settings (`VOK_AI_*`):** hosts that resolve logical roles through `Agent.roleEntry` / `Agent.resolveRole` read these overrides ahead of the built-in defaults:
  - `VOK_AI_MIND` — chat and agents (default `vokcloud:`)
  - `VOK_AI_PICTURE` — image generation (default `vokcloud:giz/z-image-turbo`)
  - `VOK_AI_VIDEO` — video generation (default `vokcloud:giz/ltx2-5-distilled`)
  - `VOK_AI_MUSIC` — music generation (default `vokcloud:giz/acestep`)
  - `VOK_AI_CUT` — background cutout (default `vokcloud:giz/ben`)
  - `VOK_AI_OBJECT` — 3D object generation (default `vokcloud:giz/trellis`)
  - `VOK_AI_EARS` — speech recognition (default `vokcloud:giz/nemotron-asr`)
  - `VOK_AI_VOICE`, `VOK_AI_FACE` — speech synthesis and face animation (default `""`, unset unless configured)

## Supported models

| Category | Command | Registered `--model` names | Output |
| --- | --- | --- | --- |
| **Image generation & editing** | `vok ai image` | `h3-image`, `flux3-klein`, `z-image-turbo`, `krea2-turbo`, `ming-image-0.2-design` | `.webp`, `.png`, `.jpg` |
| **Video with sound** | `vok ai video` | `ltx2-5-distilled` (default, auto-download), `h3` (local converted folder) | `.mp4` |
| **Upscale & cutout** | `vok ai upscale` · `vok ai cutout` | `vosr2`, `cutout` | `.png` |
| **3D objects & scenes** | `vok ai object` · `vok ai scene` | `pixal3d`, `resplat`, `idol` (`vok ai object`; `vok ai scene` uses `mira-scene` automatically) | `.glb` (mesh / rigged), `.ply` (3D Gaussians) |
| **Speech & voice cloning** | `vok ai speak` · `vok ai face` | `omnivoice`, `zonos3-mini`, `audio2face` | `.wav` |
| **Speech-to-text** | `vok ai transcribe` | `nemotron-asr` | text |
| **Audio / music & OCR** | `vok ai` workers / libraries | `acestep`, `stable-audio-3-medium`, `paddleocr-vl-1.6` | `.wav`, structured text |

Run `vok help ai <subcommand>` at any time to see the exact flags for your installed version.

## Image generation and editing (`vok ai image`)

```sh
# Text to image with MiniMax H3-Image, FLUX, or Z-Image Turbo
vok ai image "a red fox in fresh snow, 35mm film" --model h3-image --size 1024x1024 --out fox.png
vok ai image "minimalist architectural concrete pavilion" --model flux3-klein --upsample --out pavilion.png
vok ai image "cyberpunk street market at dusk" --model z-image-turbo --steps 8 --seed 42 --count 2 --out market.png

# Edit an existing image, apply LoRAs, or run Krea 2 inpaint/outpaint workflows
vok ai image "turn the sky into golden hour" --model krea2-turbo --workflow edit --ref fox.png --out fox-sunset.png
vok ai image "add a wooden cabin" --model krea2-turbo --workflow inpaint --ref fox.png --mask mask.png --out cabin.png
vok ai image "extend the forest" --model krea2-turbo --workflow outpaint --ref fox.png --outpaint "0 0 25 25" --ratio 16:9 --out wide.png
vok ai image "studio portrait" --model flux3-klein --lora ./style.safetensors:0.8 --negative "blurry" --nag 1.2 --out portrait.png
```

| Flag | Description |
| --- | --- |
| `--model NAME` | Model ID (`h3-image`, `flux3-klein`, `z-image-turbo`, `krea2-turbo`, `ming-image-0.2-design`). Defaults to the machine's default image model. |
| `--out FILE` | Output file path (`image.webp` by default; supports `.png`, `.jpg`, `.webp`). |
| `--size WxH` | Dimensions in pixels, multiples of 16 (`1024x1024` by default; `h3-image` requires multiples of 32). |
| `--steps N` | Number of denoising steps (model default if omitted). |
| `--seed N` | Random seed for reproducible outputs. |
| `--count N` | Number of images to generate (`1` by default; writes `image-1.webp`, `image-2.webp`, …). |
| `--ref PICTURE` | Reference image for editing/conditioning (repeatable: up to 16 for `h3-image`, up to 4 for `flux3-klein` and `ming-image-0.2-design`, up to 2 for `krea2-turbo` with `--workflow`; `z-image-turbo` is text-to-image only). |
| `--lora PATH[:STRENGTH]` | Stack one or more PEFT or `.safetensors` LoRAs (default strength `1.0`). |
| `--workflow KIND` | Krea 2 workflow: `edit`, `character-sheet`, `inpaint` (with `--mask`), or `outpaint` (with `--outpaint "T B L R"` and `--ratio W:H`). |
| `--negative TEXT` · `--nag SCALE` | Negative guidance prompt and scale (`1.0`–`1.5`). |
| `--upsample` | Expand short prompts with the model's built-in prompt upsampler (FLUX). |
| `--encoder HOST:PORT` | Reuse a shared text encoder server (`vok ai serve --text NAME`) across processes. |

## Video generation (`vok ai video`)

```sh
# Default video model (LTX-2.5 Distilled, auto-downloads)
vok ai video "a red fox running through deep snow at sunrise" --model ltx2-5-distilled --frames 97 --out fox.mp4

# MiniMax H3 from a local converted folder
vok ai video "ocean waves crashing on basalt cliffs" --model h3=/path/to/h3 --size 1280x704 --frames 124 --steps 6 --seed 7 --out waves.mp4
```

| Flag | Description |
| --- | --- |
| `--model NAME` | Video model (`ltx2-5-distilled` downloads automatically; `h3` uses a local converted folder via `h3=/path/to/h3`). |
| `--out FILE` | Output MP4 path (`video.mp4` by default). |
| `--size WxH` | Video resolution in multiples of 32 (model default if omitted). |
| `--frames N` | Number of frames to generate (for `ltx2-5-distilled`, `8k + 1` up to `481`, default `97`; for `h3`, `5 + 17k`, default `124`). |
| `--steps N` · `--seed N` | Denoising steps (for non-distilled models; `ltx2-5-distilled` steps are fixed) and random seed. |
| `--encoder HOST:PORT` | Connect to a shared text encoder process. |

### MiniMax H3 under tight VRAM

H3 automatically streams transformer blocks, releases staging slots, token refiner weights, and cached step tables before video decoding, and sizes VAE spatial tile batches to the GPU memory actually free (down to one tile at a time) — no extra flag is needed, and the decoded pixels match an unconstrained card.

Measured on an RTX 5090 with a CUDA memory holder leaving 8, 12, or 16 GiB free (`832x480`, `124` frames, `--steps 4 --seed 7`, 5 prompts after warmup, bit-identical MP4 output across all limits and full 32 GiB):

| Free VRAM | Median clip time | Engine peak VRAM | Peak host RAM |
| --- | --- | --- | --- |
| 8 GiB (8,191 MiB free) | 14.0 s | 7,673 MiB | 27,539 MiB |
| 12 GiB (12,287 MiB free) | 12.6 s | 11,695 MiB | 27,563 MiB |
| 16 GiB (16,383 MiB free) | 12.6 s | 15,797 MiB | 27,277 MiB |

## Upscaling and background cutout (`vok ai upscale`, `vok ai cutout`)

```sh
vok ai upscale photo.png --model vosr2 --out photo-2x.png
vok ai cutout portrait.png --model cutout --out portrait-alpha.png
```

## 3D meshes and Gaussian splats (`vok ai object`, `vok ai scene`)

```sh
# Image to textured GLB mesh (optional skeleton rigging and motion)
vok ai object fox.png --model pixal3d --triangles 30000 --out fox.glb
vok ai object character.png --model pixal3d --rig --motion standard --fps 30 --out character.glb

# Image to 3D Gaussian Splatting (.ply) or full 3D scene (.glb)
vok ai object teapot.png --model resplat --gaussians 262144 --out teapot.ply
vok ai scene room.png --out room.glb
```

| Flag | Description |
| --- | --- |
| `--model NAME` | Model for `vok ai object`: `pixal3d` (GLB mesh) or `resplat` / `idol` (3D Gaussians `.ply`). |
| `--photo` | Looser crop tuned for real photographs instead of isolated renders. |
| `--full` | Full sampling schedule instead of fast distilled sampling. |
| `--rig` · `--motion FILE` · `--clips A,B` · `--fps N` | Auto-rig a generated mesh and retarget animations from a GLB or `standard` clips. |
| `--triangles N` · `--gaussians N` | Target mesh triangle budget or Gaussian count (`32768`–`1048576`). |

## Speech synthesis and transcription (`vok ai speak`, `vok ai transcribe`)

```sh
# Text-to-speech with zero-shot voice cloning or text voice description
vok ai speak "Hello from native Vok." --model omnivoice --out hello.wav
vok ai speak "Welcome back." --model zonos3-mini --voice sample.wav --language en --out cloned.wav
vok ai speak "Good evening." --model omnivoice --describe "warm baritone, calm studio voice" --out narrator.wav

# Speech-to-text on any audio/video format supported by ffmpeg
vok ai transcribe meeting.m4a --model nemotron-asr --language en
```

| Flag | Description |
| --- | --- |
| `--model NAME` | Speech: `omnivoice`, `zonos3-mini`. Transcription: `nemotron-asr`. |
| `--voice FILE` · `--voice-text TEXT` | Reference audio clip (and optional transcript) for zero-shot voice cloning. |
| `--describe TEXT` | Describe the target voice in words when `--voice` is omitted. |
| `--face MODEL` | Pair speech output with a facial animation model (`audio2face`). |
| `--language CODE` | Language code (`en`, `ko`, `ja`, `zh`; auto-detected when omitted). |
| `--device SPEC` · `--cpu` | Target compute device for `transcribe` (`auto`, `cpu`, `npu`, `gpu:0`, `gpu:all`). |
