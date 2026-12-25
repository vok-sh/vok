# HttpArena

The [HttpArena](https://www.http-arena.com/) entry of Vok, and the local measurement that
projects it onto the board. This README owns the results.

| File | Owns |
| --- | --- |
| `server.vok` | The entry: every H/1.1 route, WebSocket and gRPC on 8080, H/1.1 over TLS on 8081, cleartext HTTP/2 on 8082, and HTTP/2, HTTP/3 and gRPC over TLS on 8443. |
| `arena.vok` | Runs the scored profiles with the load generators and arguments of the board, scaled to this machine: half of its CPUs serve and half load, and the fixed rates and the connections shrink by 64 / server CPUs (the board has 64 and 64). `SECONDS` shortens a quick comparison. It runs in a private network namespace, so that every framework keeps ports 8080 and 8081. The frameworks take turns in each of `RUNS` rounds. The load generators' own output stays in `results/raw/`, and the best run of each goes to `results/FRAMEWORK.json`. |
| `suite.vok` | The rows of the record, and the run of `vok bench`. |
| `score.vok` | Estimates for our own planning (no record has it): projects the results of Vok onto the board, through the references measured at the same time (actix, bun, dusty), and calculates the default composite of the board again. |
| `data.vok` | What both read and write: JSON as the board has it, durations, bandwidths. |

## Work directory

`HTTPARENA_WORK` holds:

- `arena/`: an HttpArena checkout;
- `tools/`: gcannon, wrk, zrk and liburing, and `h2load/`: the root folder of the image that `docker/h2load-h3.Dockerfile` of the board
  builds, with `static-h2-uris.txt` and `grpc-sum.bin` of the board in `requests/`, and `/dev` mounted in it;
- `hrun/`: `data/` and `certs/`;
- `happ/vok-arena`, and `ref/`: the built reference servers. velvet, viltrum and zix are each the root folder of the
  image that its own Dockerfile builds, in `ref/NAME/`.

It receives `results/`.

## Run

```sh
bin/vok build --release bench/app/httparena/server.vok -o "$HTTPARENA_WORK/happ/vok-arena"
bin/vok bench run app/httparena            # vok, viltrum, velvet and zix in turn; HTTPARENA_FRAMEWORKS names others
```

On a benchmark host, keep the output of the runner and record it in a checkout. VOK_BENCH_BUILD is the commit of the
server:

```sh
VOK_BENCH_BUILD=COMMIT unshare -rn vok bench/app/httparena/arena.vok vok,viltrum,velvet,zix \
  baseline limited-conn async json json-tls json-comp-4096 json-comp-16384 latency-10k latency-1m 8gbit connections \
  baseline-h2 static-h2 baseline-h2c baseline-h3 static-h3 unary-grpc unary-grpc-tls \
  echo-ws echo-ws-pipeline echo-ws-limited > runs.txt
VOK_BENCH_REPORTED=runs.txt bin/vok bench record app/httparena
```

A server that fails one run of a profile has no value there, and the note of the row names it as not measured on this
machine: the fault can be the machine's.

The comparison sources are in the external HttpArena checkout and `ref/`.
`arena.vok` uses `bench/app/lib/serve.vok` for CPU selection, server startup, and server shutdown.
It uses `tools/harness.vok` for load processes and process-tree CPU readings.

## Results

- The H/1.1 entry is `bench/app/httparena/server.vok`: every scored route, TLS on 8081 by
  `Tls.serve`, and gzip by `vok/compress`.
- `bench/app/httparena/arena.vok` measures it with the tools and arguments of the board: 8 server
  CPUs, 8 load CPUs, pinned rates / 8.
- `score.vok` projects the result onto the board: the composite of the board, with ratios to
  actix and bun measured at the same time.

### 2026-10-13

Machine: AMD Ryzen AI MAX+ 395, 16 of 32 logical CPUs online. Server CPUs
0,16,2,18,12,28,9,11 (three SMT pairs and two single threads), load CPUs
14,17,20,22,23,24,26,31. The host was shared: load average 9 to 28 during the runs. Best of 3
runs (latency profiles: 2). Compiler and SDK of HEAD 1095ecc.

The published results are `bench/results/app/httparena.json`: `vok bench show app/httparena` prints them, and
[vok.sh/docs/operations/benchmarks](https://vok.sh/docs/operations/benchmarks) shows them. `vok bench run app/httparena` measures them again.

Every framework held the fixed rates of the latency profiles (rate ratio 0.97 or more), except
dusty in 8gbit (0.91). A ratio of CPU or latency is best reference / Vok.

Vok per profile on the board: baseline 925, json-tls 936, 8gbit 979, async 858,
latency-10k 787, limited-conn 707, latency-1m 614, json-comp 534. Dusty has no row on the board,
so the projection uses actix and bun.

Profiles (callgrind, one process, portable build, 16 connections):

- json-comp: `Compress.gzip` takes 91% of the server instructions, 1.28 M instructions for each
  response of about 11 KB. `search` (sdk/core/compress.vok:301) is 41%, about 500 instructions for
  each call: the byte compare loop (sdk/core/compress.vok:315) walks up to 32 chain candidates.
  `deflate` with the inlined `tokenize` (sdk/core/compress.vok:348) is 21%. Vector growth through
  `vok_block_resize` and `memcpy` is 8%: `previous`, `tokens` and `out` grow from empty.
- json-tls: the JSON body takes 42% of the instructions (62 K for each response of 21 items on
  average): `writeInteger` (sdk/core/json.vok:315) 13%, about 150 instructions for each call, and
  `writeString` (sdk/core/json.vok:284) 14%, about 220 for each call. `SSL_read` and `SSL_write` take
  35%.
- 8gbit and json-tls: `vok_tls_server` (runtime/tls.c:288) makes a new `SSL_CTX` and parses
  the PEM key again for each connection (one `PEM_read_bio_PrivateKey` and one RSA blinding setup
  for each accept). With 16 connections, this setup took 30% of the echo instructions, as much
  as the RSA signature of the handshake. `SSL_read` takes 49% of echo. `memcpy` takes 16%: the
  10 KB body is copied by `fill` (sdk/net/http.vok:146), `readRest` (sdk/net/http.vok:257) and the
  response.

This host gives uid 1000 a hard `RLIMIT_MEMLOCK` of 8 MiB, which other io_uring users hold.
gcannon, zrk and dusty (zio) run on io_uring, so on this host they run as sub-uid 1 of the
user namespace: `unshare -U --map-auto --map-root-user -n` replaces `unshare -rn`, and
`tools/gcannon/gcannon`, `tools/zrk/zrk` and dusty's binary are `setpriv --reuid=1` wrappers.
