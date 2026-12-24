# LangArena

The 50 tests of [kostya/LangArena](https://github.com/kostya/LangArena) in Vok. The suite asks for comparable programs: the
same algorithms, written safely and in the usual way of each language. The checks of the language stay on.

```sh
bin/vok build --release bench/compiler/langarena/main.vok -o /tmp/langarena
cd LangArena
/tmp/langarena test.js              # all tests, small inputs
/tmp/langarena run.js compress::    # a filter: a lowercase substring of names
```

The output agrees with the runners of the suite: `Name: OK in 1.234s`, then `Summary`. Each answer is checked against
the checksum in `run.js` or `test.js`.

## Measure

One run of one program says little: a run on a busy machine can be 20% off. `rounds.vok` runs each test with each program in
turn, and moves the first place on in each round. RUST, C and GOOSE are the programs of the suite, built with its own Docker
files and `prod` flags.

```sh
export LANGARENA_CONFIG=LangArena/run.js LANGARENA_PROGRAMS="vok=/tmp/langarena rust=RUST c=C goose=GOOSE"
bin/vok bench run compiler/langarena
```

On a benchmark host, keep the output of `rounds.vok` and record it in a checkout. VOK_BENCH_BUILD is the commit of the Vok
program:

```sh
VOK_BENCH_BUILD=COMMIT vok run bench/compiler/langarena/rounds.vok 5 $LANGARENA_CONFIG $LANGARENA_PROGRAMS > runs.txt
VOK_BENCH_REPORTED=runs.txt bin/vok bench record compiler/langarena
```

`score.vok runs.txt LangArena/results/FILE.js` estimates the place on the board: it applies the formula of the suite's
`docs/gen.rb` to times that it scales by Rust to the machine of the board. It is for our own planning. No record has it.

## Results

[`bench/results/compiler/langarena.json`](../../results/compiler/langarena.json) holds the last measurement with every round,
and [VokBench](https://bench.vok.sh/suites/compiler/langarena) shows it. It is our own measurement, not a result of the board.
