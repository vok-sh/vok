| Memory | Model | Command |
| --- | --- | --- |
| 8, 10 or 12 GB GPU | Qwen3.5 9B | `vok serve vok-sh/Qwen3.5-9B-Vok-Q4 --slots 4 --context 65536 --kv 4 --rows 512` |
| 16 GB GPU, 32 GB RAM | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 32 --kv 4` |
| 24 GB GPU, 32 GB RAM | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 32 --context 32768 --kv 4 --no-vision --rows 512` |
| 32 GB GPU, 32 GB RAM | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 32 --context 32768 --kv 8` |
| Mac, 16 to 36 GB (untested) | Qwen3.5 9B | `vok serve vok-sh/Qwen3.5-9B-Vok-Q4 --slots 4 --context 32768 --kv 4` |
| Mac, 48 GB or more | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 4 --context 32768` |
| AMD Strix Halo | Qwen4 35B | `vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 8 --context 8192 --kv 8` |

`--slots`: chats at the same time. `--context`: the most tokens in one chat. `--kv`: bits for the chat memory (fewer bits, less memory). `--rows`: prompt tokens read in one step. `--no-vision`: no pictures, which leaves room for more speed.
