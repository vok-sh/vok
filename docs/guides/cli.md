---
description: "Build declarative, strongly-typed command-line applications with vok/cli."
---
# Build declarative CLIs

`vok/cli` lets you declare a command's options, positional arguments, subcommands, environment fallbacks, examples, and handlers once in a single typed structure. Help layout, short-flag clustering, `CLI > env > default` precedence, bounds and relationship checks, typo suggestions, shell completions, JSON Schema export, `--json` output switching, and unit-test execution derive from that single declaration.

## A single-command app

Use `Cli.app(...)` for a runnable root application and typed option builders (`Cli.flag`, `Cli.text`, `Cli.int`, `Cli.num`, `Cli.choice`, `Cli.list`, `Cli.size`, `Cli.duration`, `Cli.path`) for inputs:

```vok
import * as Cli from "vok/cli";

const myApp = Cli.app("greet", "Print a greeting.", {
    version: "1.0.0",
    options: [
        Cli.text("name", "Recipient name.", { short: "n", env: "GREET_NAME", defaultText: "world" }),
        Cli.int("repeat", "Times to print.", { short: "r", defaultInt: 1, min: 1, max: 100 }),
        Cli.flag("upper", "Print in uppercase.", { short: "u" })
    ],
    json: true,
    examples: [
        Cli.example(["--name", "Vok", "--repeat", "2"], "Greet twice")
    ],
    run: (ctx: Cli.Context): i64 => {
        const who = ctx.text("name");
        const count = ctx.int("repeat");
        const msg = ctx.flag("upper") ? `HELLO ${who}!`.toUpperCase() : `Hello ${who}!`;
        if (ctx.json) {
            ctx.ok(msg);
            return 0;
        }
        for (let i = 0; i < count; i += 1) {
            ctx.line(msg);
        }
        return 0;
    }
});

export function main(): i64 {
    return myApp.run();
}
```

When `json: true` is set on a command, `vok/cli` automatically adds `--json` (`--format json` / `ctx.json`). Passing `--help` / `-h` prints aligned Unicode-aware help and exits `0`; passing `--version` prints the declared version and exits `0`.

## Typed options, bounds, and precedence

Every option resolves in strict priority order: **CLI flag > environment variable (`env`) > declared default**. You can inspect how an option was supplied with `ctx.source(name)` (`"cli"`, `"env"`, `"default"`, or `"unset"`).

| Builder | Context accessor | Extra validation & parsing |
|---|---|---|
| `Cli.flag(name, help, spec?)` | `ctx.flag(name): bool` | Supports `negatable: true` (`--no-<name>`) and short clusters (`-uv`) |
| `Cli.text(name, help, spec?)` | `ctx.text(name, fallback?): string` | `required`, `conflicts`, `requires` |
| `Cli.int(name, help, spec?)` | `ctx.int(name, fallback?): i64` | Signed 64-bit integer with `min` / `max` bounds |
| `Cli.num(name, help, spec?)` | `ctx.num(name, fallback?): f64` | Floating-point number with `minNum` / `maxNum` bounds |
| `Cli.choice(name, choices, help, spec?)` | `ctx.text(name, fallback?): string` | Rejects unknown values with the closest valid match |
| `Cli.list(name, help, spec?)` | `ctx.list(name): Vec<string>` | Repeatable option collecting values in order |
| `Cli.size(name, help, spec?)` | `ctx.size(name, fallback?): i64` | Parses IEC/SI byte sizes (`512B`, `64K`, `4MiB`, `2GB`) |
| `Cli.duration(name, help, spec?)` | `ctx.duration(name, fallback?): i64` | Parses durations to milliseconds (`500ms`, `30s`, `5m`, `2h`, `1d`) |
| `Cli.path(name, help, spec?)` | `ctx.text(name, fallback?): string` | Checks filesystem existence when `mustExist: true` |

Option constraints are declared next to the option via `OptSpec`:

- `conflicts: ["other"]` refuses mutually exclusive options at parse time (exit code `2`).
- `requires: ["other"]` requires another option whenever this option is set.
- `global: true` shares an option across a command and all nested subcommands, appearing even when passed before the subcommand name. Child options with the same name override parent globals.
- `hidden: true` hides an option from `--help` while still showing it in `--help-all`.

## Positional arguments and subcommands

Declare positional arguments with `Cli.arg(name, help, spec?)` and trailing variadic arguments with `Cli.rest(name, help, spec?)`:

```vok
import * as Cli from "vok/cli";

function configureLogging(verbose: bool): Option<i64> {
    if (verbose) { console.error("verbose logging on"); }
    return undefined;
}
function startServer(port: i64): i64 { console.log(`serving on ${port}`); return 0; }
function restoreFrom(source: string): i64 { console.log(`restoring ${source}`); return 0; }

const admin = Cli.app("dbctl", "Manage database instances.", {
    options: [
        Cli.flag("verbose", "Verbose logging.", { short: "v", global: true })
    ],
    subcommands: [
        Cli.cmd("serve", "Start the server.", {
            options: [Cli.int("port", "Listen port.", { defaultInt: 5432, min: 1, max: 65535 })],
            run: (ctx: Cli.Context): i64 => startServer(ctx.int("port"))
        }),
        Cli.cmd("restore", "Restore a snapshot.", {
            args: [Cli.arg("source", "Backup directory.", { required: true })],
            run: (ctx: Cli.Context): i64 => restoreFrom(ctx.arg("source"))
        })
    ],
    defaultSub: "serve",
    before: (ctx: Cli.Context): Option<i64> => configureLogging(ctx.flag("verbose"))
});
```

- `defaultSub` lets top-level flags such as `dbctl --port 5433` route cleanly to `serve`, while `dbctl -v restore /bak` skips global flags to resolve `restore`.
- `before` runs before a matched command's `run` handler and can short-circuit execution by returning an exit code (for example, `return 1;` or `Option.some(exitCode)`).
- Misspelled flags or subcommand names report exit code `2` with `closest` suggestions (`Did you mean ...?`).

## Structured output and built-in introspectors

`Cli.Context` provides unified terminal and machine output through an internal sink (`ctx.line`, `ctx.error`, `ctx.ok`, `ctx.fail`, `ctx.emit`, `ctx.table`, `ctx.kv`):

- `ctx.table(headers, rows)` prints aligned Unicode tables on a TTY, tab-delimited rows when piped, and JSON arrays when `--json` (`ctx.json`) is active.
- `ctx.kv(pairs)` renders aligned key/value blocks or JSON objects.
- Built-in generators turn any `Cli.Cmd` tree into documentation, shell completions, and schemas without extra code:
  - `Cli.help(cmd, path?, helpAll?, cols?)` renders folded, hanging-indented help text.
  - `Cli.completion(cmd, shell)` generates completion scripts for `"bash"`, `"zsh"`, `"fish"`, or `"powershell"`.
  - `Cli.schemaJson(cmd)` emits a JSON Schema describing the command tree, options, and defaults.
  - `Cli.markdown(cmd)` generates reference Markdown from the declaration.

## Testing CLIs without subprocesses

Use `app.exec(args, env?, tty?)` to invoke any declared command in-process and assert on exit status, captured standard output, and captured error output:

```vok
import * as Cli from "vok/cli";

const pingApp = Cli.app("ping", "Check health.", {
    json: true,
    run: (ctx: Cli.Context): i64 => { ctx.ok("pong"); return 0; }
});
const res = pingApp.exec(["--json"]);
assert(res.code === 0);
assert(res.out.includes("\"ok\":true"));
```
