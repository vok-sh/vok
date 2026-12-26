# kostya/benchmarks

Plain Vok implementations of the five benchmark suites in
[kostya/benchmarks](https://github.com/kostya/benchmarks):

- `base64.vok`: Base64 encode/decode of 128 KiB repeated 8,192 times using `vok/text`.
- `brainfuck.vok`: Brainfuck AST interpreter (`bench.b` and `mandel.b`), supporting verbose
  unbuffered stdout and `QUIET=1` Fletcher-16 checksum mode.
- `json.vok`, `json_pull.vok`, `json_dom.vok`: Average of 524,288 coordinates from `/tmp/1.json`
  using typed `JSON.parse`, streaming `Json.reader`, and `Json.parseDocument`.
- `matmul.vok`: Dense `1500 x 1500` matrix multiplication with transposed second matrix.
- `primes.vok`: Sieve of Atkin up to 5,000,000, decimal digit Trie, BFS prefix search for `32338`,
  and sort.
- `notify.vok`: `localhost:9001` TCP notification protocol used by `kostya/benchmarks`.

## Build and run

```sh
bin/vok build --release bench/runtime/kostya/base64.vok -o /tmp/vok_base64
bin/vok build --release bench/runtime/kostya/brainfuck.vok -o /tmp/vok_brainfuck
bin/vok build --release bench/runtime/kostya/json.vok -o /tmp/vok_json
bin/vok build --release bench/runtime/kostya/json_pull.vok -o /tmp/vok_json_pull
bin/vok build --release bench/runtime/kostya/json_dom.vok -o /tmp/vok_json_dom
bin/vok build --release bench/runtime/kostya/matmul.vok -o /tmp/vok_matmul
bin/vok build --release bench/runtime/kostya/primes.vok -o /tmp/vok_primes
```

Each program runs its built-in self-test before signaling start and works standalone without a
measurement listener.

## Measure in turn

Generate `/tmp/1.json` and run `rounds.vok` with a tab-separated spec file (`ITEM\tSUBJECT\tENV\tCMD|ARG`):

```sh
bin/vok bench/runtime/kostya/rounds.vok --generate-json /tmp/1.json
bin/vok bench/runtime/kostya/rounds.vok 5 spec.tsv
```
