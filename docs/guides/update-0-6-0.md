---
description: What can break when you update from Vok 0.5 to 0.6, how to find it, and how to migrate safely.
---
# Update from Vok 0.5 to 0.6

Update from `0.5` with `vok upgrade`, then rebuild your programs. The `toolchain` field in `vok.json` needs no change. If you may need to roll back, copy `~/.vok` first.

If you deploy generations (`deploy --live URL --generation`), rebuild and redeploy them after upgrading: in `0.5.2`, a main file with top-level statements could keep an old constant value without warning.

**If a `@vok/model` field uses a named string union (`type Role = "viewer" | "editor"`), update.** In `0.5.2`, form and JSON input bypassed validation for named union fields (inline unions were checked). Check existing stored rows too.

## Checklist before you upgrade

**Look for these yourself — no error tells you, and behavior can change silently:**

- [VokDB store format](#breaking-the-store-of-vokdb): back up the store directory before the first start.
- [Conditions on optional values](#breaking-a-condition-reads-the-value): run `vok check --truth main.vok`.
- [Fields before a spread](#breaking-fields-before-a-spread) when the field is optional in the spread.
- [Async calls](#breaking-async-calls-and-their-errors-in-a-ts-file) in `.ts` files: ordering and unhandled rejections.
- [JSON and field names](#breaking-json-and-field-names), if external consumers read your JSON.
- [Texts and patterns](#breaking-texts-and-patterns-answer-as-in-javascript): `replace` with `$`, `split` with groups, `trim`, `toUpperCase`, `localeCompare`, `toFixed`.
- `[...map]` in `.ts` files (now yields `[key, value]` pairs instead of values).
- `console.log` formatting (now matches Node).
- Visitor counts behind a reverse proxy (configure `PROXIES` or `Serving.proxies`).

**Refused at runtime with a message:** `vok run --permission`, invalid values for named union model fields, zstd request bodies with a window over 8 MiB, and in VokDB mutating functions in `WHERE`/`ORDER BY` or `EXPLAIN` of a write without privilege.

**Reported by the compiler or `vok test`:** [two names of one list](#breaking-two-names-of-one-list-in-a-ts-file), required field before a spread, mutating a list through `?.` (`v.runs?.push(...)`), optional chains ending in `T | null`, `includes`/`indexOf` on records/lists in `.ts`, invalid regex literals (`E_REGEX`), and `.test.vok` files with no `test(...)` call.

## Breaking: the store of VokDB

Vok 0.6 upgrades a `0.5.2` store format on first open. After that, `0.5.2` cannot open it (`MANIFEST of an unknown format`). Stop the server or app and back up the folder first (apps using `@vok/db/app` keep it in `data/db`):

```sh
cp -a data data-0.5.2
```

To keep `0.5.2` readability during rollout, start 0.6 with `VOKDB_KEEP_FORMAT=1` from the first start. One start without it upgrades the format permanently.

In a cluster, upgrade replicas first and the primary last. Restart each replica with `--primary` pointing to the current primary. A `0.5.2` replica already connected continues under a 0.6 primary, but cannot resync from scratch unless the primary runs with `VOKDB_KEEP_FORMAT=1`.

## Breaking: a condition reads the value

**An optional value holding `false`, `0`, `NaN`, or `""` is now falsy, as in TypeScript.** In `0.5.2`, conditions only checked presence:

```ts
type Options = { verbose?: boolean; limit?: number; };
const o: Options = { verbose: false, limit: 0 };
if (o.verbose) { ... }   // ran in 0.5.2; does not run in 0.6
if (o.limit) { ... }     // same
```

Find every affected condition with:

```sh
vok check --truth main.vok
```

To test presence instead of truthiness, write `if (o.limit !== undefined)`. This also applies to `m.get(key)`, `!x`, `x ? a : b`, and optional parameters.

## Breaking: fields before a spread

**Spread values now win over earlier fields, as in JavaScript.**

```ts
type Options = { n?: number; };
const options: Options = { n: 7 };
const r = { n: 1, ...options };   // r.n was 1 in 0.5.2; is 7 in 0.6
```

- Optional fields omitted in `options` keep the earlier value; optional fields explicitly set to `undefined` in `b` during `{ ...a, ...b }` also keep `a`'s value (clear explicitly after the spread: `{ ...a, ...b, n: undefined }`).
- Required fields before a spread are a compile error (`E_DUPLICATE`). Put the spread first (`{ ...options, n: 1 }`) to keep the earlier behavior.
- Search spreads with `grep -rnE "\.\.\." --include=*.vok --include=*.ts .`.

## Breaking: two names of one list in a `.ts` file

In Vok, lists, Maps, Sets, and records are copy-on-write values rather than shared references. Compiled `.ts` code that relied on aliasing now fails to compile or warns with `W_TWO_NAMES`:

```ts
let row: string[] = []; const all: string[][] = [];
all.push(row); row.push("x");   // compile error in 0.6
```

Mutate before inserting (`row.push("x"); all.push(row);`) or mutate in place (`all[0].push("x")`). Run `vok check` on each file to see all `W_TWO_NAMES` warnings. Classes and `.vok` files are unchanged.

## Breaking: async calls and their errors in a `.ts` file

Unawaited async calls in `.ts` now run to completion in JavaScript order instead of stopping when the caller returns:

```ts
import {sleep} from "vok/task";
async function save(): Promise<void> { await sleep(5); console.log("saved"); }
async function run(): Promise<void> { save(); console.log("run ends"); }
await run();   // 0.5.2 printed only "run ends"; 0.6 also prints "saved"
```

- **Unhandled rejections now exit with code 1** on CLI programs (servers log and continue). Await and handle async calls.
- Programs now wait for active timers and async calls before exiting. Clear intervals that should not keep a process alive.
- `.vok` files keep structured concurrency: unawaited calls end with their caller.

## Breaking: JSON and field names

| Expression | 0.5.2 | 0.6+ |
| --- | --- | --- |
| `JSON.stringify(pair)` for `[string, number]` `["a", 1]` | `{"first":"a","second":1}` | `["a",1]` |
| `JSON.stringify(user)` where `email: string \| null` is `null` | omits `email` | `"email":null` |
| `Object.keys(patch)` for `{}` of `{ name?: string }` | `name` | empty |

Vok 0.6 reads both old and new tuple JSON forms and treats missing nullable fields as `null`, so existing files stay readable, but external JSON consumers may see the new format.

## Breaking: texts and patterns answer as in JavaScript

| Call | 0.5.2 | 0.6+ |
| --- | --- | --- |
| `"a-b".replace("-", "[$&]")` | `a[$&]b` | `a[-]b` |
| `"a-b".replaceAll("-", "$$")` | `a$$b` | `a$b` |
| `"a1b2".split(/(\d)/)` joined with `,` | `a,b,` | `a,1,b,2,` |
| `"\uFEFFx\u00A0".trim()` | kept both | `x` |
| `"élan".toUpperCase()` | `éLAN` | `ÉLAN` |
| `["b", "A", "a"]` sorted by `localeCompare` | `A,a,b` | `a,A,b` |
| `(1.45).toFixed(1)` | `1.5` | `1.4` |
| `(-0.004).toFixed(2)` | `0.00` | `-0.00` |

- Use `replaceLiteral` / `replaceAllLiteral` when replacement text may contain `$`.
- Use `asciiUpperCase` / `asciiLowerCase` for ASCII-only headers, extensions, or protocol tokens.
- Invalid regex literals now fail at compile time (`E_REGEX`), and `/u` rejects invalid escapes and unsupported `\p{...}`.

## Other breaking changes from 0.5

- **`console.log` format:** now matches Node (columnar arrays, class names, `%s`/`%d`/`%o`, absent optional fields omitted).
- **Optional list mutation (`?.push`):** `v.runs?.push("c")` is now `E_BORROW`; assign back (`v.runs = [...(v.runs ?? []), "c"]`). `m.get(k)?.push(x)` still mutates the map.
- **Optional chains ending in `T | null` (`.ts`):** `o.p?.a === null`, `=== undefined`, and `${o.p?.a}` now require `== null` or checking `o.p` first.
- **`[...map]` and `Array.from(map)` (`.ts`):** now return `[key, value]` pairs instead of values. Use `[...map.values()]` for values.
- **Object search in lists (`.ts`):** `includes`, `indexOf`, and `lastIndexOf` on records or lists are now a compile error (use `.some(...)` / `.findIndex(...)`).
- **Named union model fields:** `@vok/model` now rejects values outside a named string union from forms and JSON.
- **Proxy headers for visitor counts:** `Social` and page events trust `X-Forwarded-For` only from proxies listed in `PROXIES` or `Serving.proxies`.
- **zstd request bodies:** `Http.content` rejects zstd windows over 8 MiB with HTTP 413 (`--long=23` max, no `--ultra`).
- **`vok run --permission` removed:** stops with an error; use OS isolation (containers or bubblewrap) instead.
- **VokDB `EXPLAIN` and mutating functions:** `EXPLAIN UPDATE`/`DELETE` now requires write privilege; functions that write tables are rejected in `WHERE`, `ORDER BY`, or set-returning select lists.
- **Empty test files:** a `.test.vok` file with no `test(...)` call now fails with `no tests`.

For current TypeScript differences, Python interop status, and full release notes across `0.6.x`, see [Differences from TypeScript](../reference/typescript.md), [JavaScript, TypeScript and Python](javascript-python.md), and the [Changelog](https://vok.sh/changelog).
