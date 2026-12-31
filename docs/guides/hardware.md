---
description: Inspect hardware, discover devices and choose the Vok API for GPU compute, sensors, audio, cameras and other devices.
---
# Hardware and devices

VokHW gives a program access to the machine's devices. Discovery, device permissions and compute support are
separate steps.

## Inspect the machine

Start with `vok doctor` and `vok llm devices`. `vok doctor` checks the toolchain, system libraries, and visible GPUs; `vok llm devices` lists each GPU backend, architecture, and VRAM/GTT capacity available for compute and inference.
[`examples/systems/devices.vok`](https://github.com/vok-sh/vok/blob/main/examples/systems/devices.vok) reads the platform and the hardware-monitor sensors
that the operating system shows: `vok examples/systems/devices.vok`. Its output depends on the host. Containers may expose no sensors.
An empty list is not a claim that the host has no devices.

## GPU backends (`@vok/hw/gpu`, `@vok/hw/kernel`)

<!-- hardware -->
**It very likely runs on your GPU.** Vok ran, with at least one model, on these: **measured by us** RTX 5090, RTX 4090, RTX 4060 Laptop, RTX PRO 6000, H100, Strix Halo and M5 Pro; **in our daily use** RTX 3090, RTX 4070 Ti SUPER and RTX 4080; **reported by users** RTX 5080, RTX 5060 Ti, RTX 3080 Ti, RTX 3060, GTX 1080 Ti, A10, DGX Spark, RX 9070 XT, RX 6800 and M4 Pro. **The others below are untested by us.** The same GPU code serves them, so please try yours. [VokBench](https://bench.vok.sh/llm) shows the recorded runs.

- **NVIDIA:** RTX 50 (RTX 5090, 5080, 5070 Ti, 5070, 5060 Ti), RTX 40 (RTX 4090, 4080, 4070, 4060), RTX 30 (RTX 3090, 3080, 3070, 3060), RTX 20, GTX 16 and GTX 10 (GTX 1080 Ti), RTX PRO 6000, DGX Spark, A100, H100, H200, B200
- **AMD:** RX 9000 (RX 9070 XT), RX 7000 (RX 7900 XTX), RX 6000 (RX 6800), Strix Halo, Instinct MI300X
- **Apple:** M1 to M5, also Pro, Max and Ultra (M3 Max, M4 Pro)

Vok runs on Linux, Windows x64 and macOS. Use a recent driver (AMD: ROCm on Linux, the HIP SDK on Windows). `vok llm devices` shows the GPUs that Vok sees. The memory of your card decides which model fits; RTX 20, GTX and RX 6000 cards are slower. With no GPU, most models run on the CPU.

**It does not work?** [Open an issue](https://github.com/vok-sh/vok/issues/new?template=bug.yml) with the output of `vok doctor` and `vok llm devices`. We want to fix it.

**Not yet:** Intel Arc ([follow the issue](https://github.com/vok-sh/vok/issues/14)) and Windows on ARM. Alpine Linux and Intel Macs use the CPU only.

<!-- /hardware -->

Vok ships an Apache-2.0 GPU kernel compiler and driver loader with three backends from one kernel IR (`@vok/hw/kernel`):

| Backend | Hardware | Driver | Systems |
| --- | --- | --- | --- |
| **NVIDIA CUDA (PTX)** | GTX 10 and newer; the low-precision tensor-core paths start at `sm_80` (RTX 30, A100) | NVIDIA driver (`libcuda.so.1` / `nvcuda.dll`); glibc on Linux | Linux x86-64 and ARM64, Windows x64 |
| **AMD ROCm / HIP** | RX 6000, 7000 and 9000, Strix Halo, Instinct | ROCm (`libamdhip64.so`) on Linux; the HIP SDK on Windows | Linux x86-64, Windows x64 |
| **Apple Metal** | Apple Silicon (M1–M5) | The Metal framework of macOS | macOS |

```typescript vok sketch
import * as Gpu from "@vok/hw/gpu";
import * as K from "@vok/hw/kernel";

// Discover devices, allocate buffers, compile portable kernel IR for CUDA / ROCm / Metal, and launch:
const gpu = Gpu.open(0)!; // selects first available GPU backend
```

### Record work and replay it

`gpu.record(work)` runs `work` once and keeps the kernels that it launches as one `Recording`. `gpu.replay(rec)` starts them
all with one driver call, on the values that the same buffers hold then. A host loop that launches the same kernels at
each step spends less time in the driver this way. `gpu.release(rec)` frees the recording.

A loop whose end depends on a value on the GPU (a solver that stops when it converges, a decoder that stops at an end
token) must otherwise read that value back at each step. `gpu.recordWhile(work)` records the loop itself: `work` gets a
handle, a kernel in it says with `setGraphConditional` whether to run again, and one replay runs all the steps with no
read by the host:

```typescript vok sketch
// `state` holds the step count and the limit. The kernel adds 1 and asks for another step while it is below the limit.
const step = gpu.compile("count up", (): K.Kernel => {
    let k = K.kernel("count_up", 32);
    const state = k.buffer("state", K.E_I32); const handle = k.scalar("handle");
    k.when(k.eq(k.tid(), k.long(0)));
    const next = k.add(k.load(state, k.long(0)), k.int(1));
    k.store(state, k.long(0), next);
    k.setGraphConditional(handle, k.select(k.lt(next, k.load(state, k.long(1))), k.int(1), k.int(0)));
    k.end();
    return k;
});
const loop = gpu.recordWhile((handle: u64): void => { gpu.launch(step, 1, 32, [state.address(), handle])!; });
if (loop !== undefined) { gpu.replay(loop); gpu.sync(); }   // else: launch the steps from a host loop
```

`recordWhile` needs a CUDA driver of version 12.4 or later and gives `undefined` elsewhere; `gpu.supportsWhile()` says so
before any work. Keep a host loop for the other GPUs. The loop has no step limit of its own: let the kernel count the steps and stop.

## Choose an API

| Task | Owner | Next step |
| --- | --- | --- |
| CPU features, caches and memory nodes | `vok/machine` | [System internals](../internals/system.md) |
| Discover devices, sensors and board readings | `@vok/hw/device` | [`examples/systems/devices.vok`](https://github.com/vok-sh/vok/blob/main/examples/systems/devices.vok) |
| Allocate device memory and execute compute kernels | `@vok/hw/gpu`, `@vok/hw/kernel` | [GPU backends](#gpu-backends-vokhwgpu-vokhwkernel) |
| Cameras, audio, video codecs, input, TPM and RDMA | `@vok/hw` modules | [`hw/README.md`](https://github.com/vok-sh/vok/blob/main/hw/README.md) |
| File, socket or process I/O | `vok/system` | [Language guide](language.md#files-and-the-network) |

Device nodes and drivers have operating-system permissions. Pass the required `System` or opened device to the
function that uses it. Grant access to the device you need rather than running an entire application as root.

## Check support and diagnose a failure

1. Confirm the device is visible inside the environment that runs the program.
2. Check its driver and device-node permissions with `vok doctor` and the operating system's tools.
3. Run the small example for the API you need before loading a large model.
4. Check the drivers, memory and device types that your operation or model requires.
5. When reporting a failure, include the toolchain version, device and driver, diagnostic and smallest program.

The compute internals distinguish backend implementation and measured hardware results.
Do not infer physical-device support from a code-generation test alone.

## Freestanding CPUs

The native compiler can emit freestanding code for ARMv6, ARMv7, AArch64,
RV32, RV64, Xtensa LX7 and AVR. This is compiler-level freestanding code generation from the supported development
host; it does not mean the hosted SDK or `vok build --target` ships turnkey board firmware images for each
chip (`vok build --target` cross-links static Linux executables for `x86_64/aarch64/riscv64-unknown-linux-none`,
`x86_64-pc-windows-gnu`, and `aarch64-apple-darwin`). Use `vok/machine` `firmwareTarget` for CPU toolchain facts and
`vok/target` for machine operations. The compiler owns reset instructions and
ABI; the image owns board addresses, memory placement and which CPUs to start.
The [compiler contract](../internals/compiler.md#freestanding-and-kernel-images)
is the source for reset requests, linker symbols and PSCI startup.

`vok/linux` owns Linux LP64 wire identities, syscall-number decoding and
record packing for x86-64, AArch64 and RV64; it stays portable. Native code reads
the Linux structs (`timespec`, `iovec`, `msghdr`, `statx`, ...) through the
`@Packed` records of `vok/linux/abi`. A kernel decodes a native number to
a named operation before applying shared syscall policy. Seccomp still receives
the original number and audit architecture; a restarted call keeps its original
number. These ABI facts do not provide an MMU, signal frame, scheduler or driver
port for a different CPU.

RV32 and Xtensa have ELF32 wire identities and reviewed scalar syscall decoding
in the same module. Their process profiles provide native traps and return to
the kernel caller. Xtensa supports a Call0 kernel with windowed process code;
this does not provide FDPIC linking, libc, a filesystem or Bash by itself.
