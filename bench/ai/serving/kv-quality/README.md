# Does a 4-bit KV cache lose answers?

Measured on January 1 and 2, 2027: Qwen4-35B-A3B on one RTX 5090, the same 1,199 long questions with a KV cache of 16, 8 and 4 bits.
On these questions 4 bits cost no measurable share of correct answers.

| Questions | Count | `--kv 16` | `--kv 8` | `--kv 4` |
| --- | --- | --- | --- | --- |
| All | 1,199 | 82.4 % | 81.5 % | 82.7 % |
| 8K context | 400 | 82.0 % | 80.5 % | 81.2 % |
| 16K context | 400 | 83.5 % | 83.0 % | 85.5 % |
| 28K context | 399 | 81.7 % | 81.0 % | 81.5 % |
| Follow four linked records | 300 | 36.7 % | 34.7 % | 39.3 % |
| Add two numbers | 299 | 94.6 % | 93.3 % | 93.6 % |
| Last state of an item | 300 | 98.3 % | 98.0 % | 98.3 % |
| One record among similar ones | 300 | 100.0 % | 100.0 % | 99.7 % |

Each question was answered by all three, so the pairs can be compared one by one:

| Pair | Only the first is right | Only the second is right | Difference | 95 % interval | McNemar p |
| --- | --- | --- | --- | --- | --- |
| 4-bit minus 16-bit | 50 | 46 | +0.3 points | -1.3 to +1.9 | 0.76 |
| 8-bit minus 16-bit | 38 | 49 | -0.9 points | -2.4 to +0.6 | 0.28 |
| 4-bit minus 8-bit | 60 | 45 | +1.3 points | -0.4 to +2.9 | 0.17 |

## What this does not show

- The questions are made by a program: find, follow, add or track records in 8,000 to 28,000 tokens of log text. They say nothing of writing,
  code or contexts longer than 28,000 tokens.
- The answers are not identical. In the first 300 questions and 180 summaries, 4-bit and 8-bit caches chose another most likely next token at 7 % of the
  positions with the same text before them.
- In the first 300 questions alone, 16 bits scored highest (84.0 %, 80.3 % and 82.0 % for 16, 8 and 4 bits). We asked 900 more because 300 were too few to tell.
- Following four linked records is hard for the model with every cache: most wrong answers come from there.

## Files

- [`questions.csv`](questions.csv): every question with its right answer, the three answers and whether each was right. One question of the first
  set came up again in the second; it counts once, with its second answers.
- [`kv_bench.py`](kv_bench.py): makes the questions from a fixed seed, asks an OpenAI-compatible server and checks the answers.

## Run it again

Vok was a build before 0.6.8 (`e254958de2`), the model [`vok-sh/Qwen4-35B-A3B-Vok-NV4`](https://huggingface.co/vok-sh/Qwen4-35B-A3B-Vok-NV4), driver 595.112.07.
Start the server once for each of 16, 8 and 4:

```sh
vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --port 18394 --context 32768 --slots 4 --kv 4 --no-vision --prefix off
```

Then ask the first 300 questions, and the 900 others:

```sh
python3 kv_bench.py --port 18394 --lengths 8000,16000,28000 --count 100 --concurrency 4 --max-tokens 32 --top-logprobs 20 --mode qa --out first.jsonl
python3 kv_bench.py --port 18394 --lengths 8000,16000,28000 --count 300 --concurrency 4 --max-tokens 32 --top-logprobs 20 --mode qa --seed-offset 500000 --out second.jsonl
```
