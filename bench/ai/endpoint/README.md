# ai/endpoint: any chat server

Measures any server that speaks the OpenAI chat protocol, on this machine or another one: Vok, vLLM, SGLang, llama.cpp, Ollama
and others. It asks the server for its model, engine and settings, and then asks fixed questions.

```sh
vok bench run ai/endpoint -- --url http://127.0.0.1:8000                              # some minutes
vok bench run ai/endpoint --out run.json -- --url http://127.0.0.1:8000 --suite full --concs 4,8,32 --no-thinking
```

The words after `--` are the flags of this suite. `suite.vok` lists them.

- **Answers.** Three questions have one right answer. When one answer is wrong, the run fails: a fast server that answers wrongly
  is not a result.
- **One chat.** Tokens a second from the first piece of the answer to the last one.
- **Many chats.** All tokens of all chats over the time from the first request to the last answer.
- **Mixed chats** (`mixed-N`, only with `--suite full`). Each chat asks for another kind of work and starts a quarter of a second
  after the one before. The time counts those starts, so with short answers they limit this number and not the server: compare
  the first token too.
- **First token.** From the request to the first piece with text.
- **An answer in one piece.** A server that does not stream has no first token, and tokens over the whole time are only the least
  speed that it can have. Its rows say "arrived in one piece" and have ids of their own (`/solo-whole`, `/first-whole`), so nothing
  ranks them beside streamed answers. When only some of many chats arrive so, the row says how many.
- **Reading.** Prompt tokens that were not in the cache, over the time to the first token.

A model that reasons first gives a longer answer. Compare two servers with the same `--no-thinking`, the same counts of chats and
the same model files. The questions are the set `suite-v1`: a change of a question needs a new name of the set.

The files: `suite.vok` (flags, rows and facts), `server.vok` (what a server says about itself), `machine.vok` (this machine and its
power), `workloads.vok` (the questions), `runner.vok` (requests and time), `studio.vok` (a page that shows the run).
