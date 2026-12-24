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

One run of one program says little: a run on a busy machine can be 20% off. A number that we publish comes from these
two programs.

```sh
bin/vok run bench/compiler/langarena/rounds.vok 5 LangArena/run.js vok=/tmp/langarena rust=RUST c=C goose=GOOSE > runs.txt
bin/vok run bench/compiler/langarena/score.vok runs.txt LangArena/results/2026-11-28-kostya-ms7c37.js
```

- `rounds.vok` runs each test with each program in turn, and moves the first place on in each round. RUST, C and GOOSE are
  the programs of the suite, built with its own Docker files and `prod` flags.
- `score.vok` takes the median of the rounds and applies the formula of the suite's `docs/gen.rb`. It scales each local time
  by Rust, measured beside it, to the machine of the board. The result is a projection. It is not a rank on the board.

## Results

The suite has no published record now. The one of 2026-10-09 was a projection onto the board, and the programs have changed
since. The next record is one run of all 50 programs in Vok, Rust, C and Goose in turn, on one machine.
