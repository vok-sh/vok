# Qwen4-35B-A3B on one card

40 questions (`list.vok`) to two OpenAI chat servers on the same GPU. `suite.vok` starts them in turn on port 8199, and
`ask.vok` measures one round: each question alone, then 4 to 32 at once.

```sh
export LLM_SERVE_VOK="./llm serve MODELS/Qwen4-35B-A3B-Vok-NV4 --port 8199 --slots 32 --context 32768 --kv 8"
export LLM_SERVE_BASALT="./basalt serve MODELS/Qwen4-35B-A3B-NVFP4.basalt --kv int8 --ple-io ram --drafter dflash2 --max-running 32 --max-context 32768 --port 8199"
bin/vok bench run ai/serving/questions
```

A host without a checkout can keep the lines of `ask.vok` in one file, one line a round, the servers in turn. The file starts
with the `bench-head` lines (commit, tree, machine, date) and a `bench-version` line for each server, and then
`VOK_BENCH_REPORTED=FILE bin/vok bench record ai/serving/questions` reads it.

The time of an answer starts at its first piece with text. A server can send an empty piece at once: counted from there, the
wait for the first token becomes writing time, and that server looks 15 to 20% slower than it is.

The rounds of 2026-12-24 were measured with a Python client that sends the same requests and writes the same lines.
