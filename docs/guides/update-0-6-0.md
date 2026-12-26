---
description: What can break when you update to Vok 0.6.0, how to find it, and every change with its known limits.
---
# Update to Vok 0.6.0

Vok 0.6.0 repairs programs that gave a wrong value without an error: changes of a list or a variable that were lost, conditions that took `false` and 0 for true, functions made in a `for` loop, and texts, numbers and JSON that differed from JavaScript. Programs built with an installed toolchain on x86-64 Linux and Intel Macs run at their full speed, and debug builds work again. Update from any earlier version with `vok upgrade`, then build your programs again. The number in the `toolchain` field of a `vok.json` needs no change. `vok upgrade` offers only the newest version: if you may want to go back, copy the folder `~/.vok` first.

If you deploy generations (`deploy --live URL --generation`), build them again with 0.6.0 and deploy them again. In 0.5.2, a program whose main file has statements at its top could keep the old value of a constant that you had changed, and neither the build nor the deploy said so. No cache has to be cleared.

**If a model of your app has a field with the name of a union, update.** With `type Role = "viewer" | "editor"`, a field `role: Role` of `@vok/model` did not check its values: a form or JSON could bring another text. The same holds for `Option<...>` and after `null |`. A union written in the field itself (`role: "viewer" | "editor"`) was checked, so with 0.5.2 write it there. Check the stored rows of such fields too.

Nineteen changes can break a program. Seven have a part of their own below. The others are marked **Breaking** in the lists under Changed and Fixed.

**Look for these yourself. No error tells you, and the program may do something else:**

- [The store of VokDB](#breaking-the-store-of-vokdb): make a copy of its folder before the first start.
- [Conditions](#breaking-a-condition-reads-the-value) on an optional value: `vok check --truth main.vok` lists every place.
- [Fields before a spread](#breaking-fields-before-a-spread), where the field is optional in the spread.
- [Async calls](#breaking-async-calls-and-their-errors-in-a-ts-file) in a `.ts` file: their order, and an error that nothing awaits now ends the program.
- [JSON and field names](#breaking-json-and-field-names), if another program reads your JSON.
- [Texts and patterns](#breaking-texts-and-patterns-answer-as-in-javascript): `replace` with `$`, `split` with groups, `trim`, `toUpperCase`, `localeCompare`, `toFixed`.
- `[...map]` in a `.ts` file, if you wanted the values.
- The output of `console.log`, if a program reads it.
- Visitor counts, if your app stands behind a proxy: name it in `PROXIES`.

**These are refused while the program runs, with a message:** `vok run --permission`, a text that is not in the union of a model field, a zstd request body with a large window, and in VokDB some functions that change data and `EXPLAIN` of a change without its privilege.

**The compiler or `vok test` tells you of these:** [two names of one list](#breaking-two-names-of-one-list-in-a-ts-file) in most programs, a required field before a spread, a change through `?.` to a list, a chain that ends in `T | null`, a search for an object in a list, a pattern that does not compile, and a test file with no test.

## Breaking: the store of VokDB

Vok 0.6.0 opens a store that 0.5.2 wrote and changes its form. After that, 0.5.2 does not open it: it stops with `MANIFEST of an unknown format` and changes no file. Make a backup first. Stop the server, or the app that holds the store, then copy its folder (an app with `@vok/db/app` keeps it in `data/db`):

```sh
cp -a data data-0.5.2
```

To keep the way back open, start 0.6.0 with `VOKDB_KEEP_FORMAT=1` from its first start on. Only the value 1 does it. It then writes only what 0.5.2 reads. One start without this setting changes the form for good.

To update a cluster, update the replicas first and the primary last. Start a replica again with `--primary` and the address of the present primary. A replica of 0.5.2 that is already connected goes on under a primary of 0.6.0, but it cannot copy the files anew from it, unless the primary runs with `VOKDB_KEEP_FORMAT=1`: install 0.6.0 on it.

## Breaking: a condition reads the value
**An optional value that holds `false`, `0`, `NaN` or `""` is now false in a condition, as in TypeScript.** In 0.5.2 a condition asked only whether the value was there:

```ts
type Options = { verbose?: boolean; limit?: number; };
const o: Options = { verbose: false, limit: 0 };
if (o.verbose) { ... }   // ran in 0.5.2, and does not run now
if (o.limit) { ... }     // the same
```

- **There is no error, and the program may do something else.** This command lists every such place, with its line. Run it for each file of your program:

```sh
vok check --truth main.vok
```

- **To ask whether the value is there,** write `if (o.limit !== undefined)`. The same holds for `const n = m.get(key); if (n)`, for `!x`, for `x ? a : b` and for an optional parameter.

## Breaking: fields before a spread
**The value of the spread now wins, as in JavaScript.** Some programs give another result, and most of those get no error.

```ts
type Options = { n?: number; };
const options: Options = { n: 7 };
const r = { n: 1, ...options };   // r.n was 1 in 0.5.2, and is 7 now
```

- **No error, another result:** the field is optional in the spread, as above. A field that `options` leaves out keeps the value before it; in `{ ...defaults, ...options }` it could become `undefined`.
- **An optional field that was set to `undefined`:** in `{ ...a, ...b }` of one type, `b` won with every field, also with those that it left out. A field `n?: T` that is `undefined` in `b` now keeps the value of `a`. To clear it, write it after the spread: `{ ...a, ...b, n: undefined }`. A field written `T | null` or `T | undefined` is always there, so `b` still clears it.
- **A compile error, `E_DUPLICATE`:** the field is required in the spread, so the value before it is never used. Leave that value out, or write `{ ...r, n: 1 }` to keep the old result.
- **To find them:** search for the spreads: `grep -rnE "\.\.\." --include=*.vok --include=*.ts .` Calls such as `f(a, ...rest)` and lists such as `[...a]` also match; of these only `[...map]` of a Map in a `.ts` file changed (see Changed). To keep the old result, put the spread first: `{ ...options, n: 1 }`.

## Breaking: two names of one list in a `.ts` file

In TypeScript two names can hold one list, Map, Set or record, and a change through one shows through the other. In Vok the second name holds a copy. A compiled `.ts` file that depended on the change printed another value than Node, without an error. Many such programs do not compile now:

```ts
let row: string[] = []; const all: string[][] = [];
all.push(row); row.push("x");   // an error now
console.log(all);               // 0.5.2 printed [ [] ], Node prints [ [ 'x' ] ]
```

Make the change before the value goes into the other place (`row.push("x"); all.push(row);`), or make it in that place (`all[0].push("x")`). Where a call hides what happens to the value, you get the warning `W_TWO_NAMES` in place of the error, and the program runs as before. Run `vok check` on each file: `vok run` does not show every warning. **Not all such programs are found:** when one function puts the same list in two places, as `byId.set(k, l); order.push(l);`, a later change through one place does not show in the other, without a word. The warning may also stand at a line that is right. Classes are not concerned, and nothing changes in `.vok` files.

## Breaking: async calls and their errors in a `.ts` file

An async call now runs in the order of JavaScript, and a call that nothing awaits runs to its end. In 0.5.2 it vanished, without an error, when its caller ended:

```ts
import {sleep} from "vok/task";
async function save(): Promise<void> { await sleep(5); console.log("saved"); }
async function run(): Promise<void> { save(); console.log("run ends"); }
await run();   // 0.5.2 printed only "run ends"; now "saved" follows, as in Node
```

- **An error that nothing awaits now ends the program with exit code 1** and a report on standard error, as in Node. In 0.5.2 such a program hid the error and ended with 0, so a script or a service that passed before can fail now. The error was there before: await the call and handle it. A server writes the report and goes on.
- **A program now waits for its timers and its calls,** also when `main` returns a number. An interval that is never cleared keeps it alive.
- **Not in Vok yet,** each refused with a message: `Promise.race`, `Promise.allSettled`, `.then`, `.catch`, `.finally` and `setTimeout(async () => ...)`.
- **`.vok` files keep their rule:** a call that is not awaited ends with its caller.

## Breaking: JSON and field names
| Program | 0.5.2 | 0.6.0 |
| --- | --- | --- |
| `JSON.stringify(pair)`, where `pair` is `["a", 1]` of the type `[string, number]` | `{"first":"a","second":1}` | `["a",1]` |
| `JSON.stringify(user)`, where `email: string \| null` is `null` | leaves `email` out | `"email":null` |
| `Object.keys(patch)`, where `patch` is `{}` of the type `{ name?: string }` | `name` | nothing |

- **Files and answers of 0.5.2 go on.** 0.6.0 reads both forms of a pair, and an absent `email` as `null`. 0.5.2 also reads the new forms. Another program that reads your JSON may need a change.
- **A field `name?: T`** that is empty is left out, as before. A field `name?: T | null`, which `JSON.parse` refused, can now be read.

## Breaking: texts and patterns answer as in JavaScript
These calls gave another result without an error:

| Call | 0.5.2 | 0.6.0 |
| --- | --- | --- |
| `"a-b".replace("-", "[$&]")` | `a[$&]b` | `a[-]b` |
| `"a-b".replaceAll("-", "$$")` | `a$$b` | `a$b` |
| `"a1b2".split(/(\d)/)`, joined with `,` | `a,b,` | `a,1,b,2,` |
| `"\uFEFFx\u00A0".trim()` | kept both signs | `x` |
| `"élan".toUpperCase()` | `éLAN` | `ÉLAN` |
| `["b", "A", "a"]` sorted by `a.localeCompare(b)` | `A,a,b` | `a,A,b` |
| `(1.45).toFixed(1)` | `1.5` | `1.4` |
| `(-0.004).toFixed(2)` | `0.00` | `-0.00` |

- **A new text that is not a constant:** in `s.replace(a, b)` a `$` in `b` now has its meaning of JavaScript. Write `s.replaceLiteral(a, b)` or `s.replaceAllLiteral(a, b)` to put `b` in as it is.
- **Names of protocols and files:** `toUpperCase` and `toLowerCase` now change the letters of every script. For a header, a file ending or a language code, `asciiUpperCase` and `asciiLowerCase` change A to Z alone.
- **`toFixed`** rounds the exact value that is stored. Of the 100,000 numbers from 0.000 to 99.999, 3 in 100 changed with two digits.
- **A pattern that does not compile**, such as `/(a/`, is now an error where it is written, `E_REGEX`. Before, the program stopped when it first used the pattern.
- **A pattern with the `u` flag** refuses an escape that is not one, such as `\q`, `\e`, `\x4` or a wrong `\u`. It also refuses `\p{...}`, which Vok does not have. Before, such a pattern compiled and matched something else.

## Added
- **Sign-up rules of an app.** `joins` in the sign-in of `@vok/app` is called for each new account, from a sign-up or from a first mailed link. The app lets the person in or refuses with its own message, and a refusal stores nothing.
- **Sign-in with one address.** With `entry`, the sign-in page of `@vok/app` asks for an email address, and a code and a link go to it. The owner of the address is signed in, gets an account or joins a list, and the page says the same for every address. `human` asks for a person check (`Auth.turnstile`) before a mail goes out or an account is made. Limits count by client and by mailbox; name your proxies in `proxies`. With `human`, people who share an address, such as an office, may ask for 60 sign-in mails in 15 minutes; without it, for 15.
- **Who may enter.** `Admission` in `@vok/app` keeps a policy, invitations and a waiting list for an app that opens in steps.
- **`Date`.** `new Date(...)`, `Date.now()`, `Date.parse`, `Date.UTC`, the `get` and `set` methods, the texts and the comparison of two dates work in `.ts` and `.vok` files, in local time and in UTC. Before, a compiled program had `Date.now()` alone, and only in a `.ts` file. `toLocaleString` and its relatives are refused at compile time.
- **HTTP/3 of a server.** A server with TLS (`TLS_DOMAINS`, `Http3.serveTls`) now serves HTTP/3 too, on the UDP port with the number of its HTTPS port. Open that port in the firewall to use it. In 0.5.2 the port did not open, and nothing said so. If it cannot open now, one line on standard error says why and HTTPS goes on.
- **`Map.reserve`.** A map whose size is known takes its room at once: `m.reserve(1000)`.
- **What a process waits for.** `vok profile attach --stalls` counts the waits of a running process for instructions, execution, caches and address translation.
- **`VOK_IO_URING=0`.** With this setting a program reads and writes files and connections without io_uring. It still opens one ring to wait for events.
- **Every array of a JSON document.** `JsonDocument.arrays()` gives the node number of each array of a document in one pass, also of the arrays inside arrays.
- **Size of a VokDB column.** `pg_stat_vokdb_columns` shows what each column takes on disk, and `pg_relation_size` counts what a table takes there. Before, a table that was on disk could show 0.
- **gRPC methods with one reply.** `Grpc.unary(path, handler)` makes a method that takes one message and gives one: the handler returns the reply or throws a `Status`. Reply and status leave in one write.
- **Multiply and add.** `mulHigh(a, b, c, d)` gives the high 64 bits of `a * b + c + d` for `u64` values, which always fits 128 bits. `mulHigh(a, b)` is as before.

## Changed
- **Breaking: `console.log` prints as Node does.** Lists of more than six items stand in columns, a value of more than 80 characters takes one item a line, an instance shows the name of its class, an absent `name?: T` is left out, and `%s`, `%d` and `%o` work in a first text that is a constant. A program that reads this output may need a change.
- **Breaking: a change through `?.` to a list in an optional field is refused.** `v.runs?.push("c")` lost the change without an error, and is now `E_BORROW`. Write `v.runs = [...(v.runs ?? []), "c"];`, or `let runs = v.runs ?? []; runs.push("c"); v.runs = runs;`. The same holds for a local variable and a field of a class. `m.get(k)?.push(x)` is taken and changes the map.
- **Live updates that keep old code.** `vok live` tells you to restart the program when a change to a type keeps older code running. Before, it reported the new generation as published while the old code still answered.
- **Breaking: `EXPLAIN` in VokDB.** For an `UPDATE` or `DELETE` it shows how the rows are found, and it now needs the privilege of that change.
- **Breaking: a chain that ends in a field `T | null`.** With `p?: { a: string | null }`, `o.p?.a` may be `null` or `undefined`. In a `.ts` file `o.p?.a === null`, `=== undefined` and `${o.p?.a}` are now an error that names both forms to write, since the answer for the other empty value was wrong. Ask with `== null`, or for `o.p` first.
- **Breaking: functions that change data, in VokDB.** `WHERE f(1)`, `ORDER BY f(1)` and a function that returns a set of rows, in a select list, are refused when `f` writes to a table, and in some cases when it draws a new value. Before, `f` ran once for all rows, so a function that inserts a row inserted one for the whole table. `random()` itself and `f(column)` work as before.
- **Four to eight chats at once.** With a model of experts that drafts in blocks, such as Qwen4-35B-A3B, the chats now share the rows of a step by the chance of each draft to be right. Before, each chat had the same number of drafts.
- **Breaking: visitor counts behind a proxy.** Page events and the views and likes of `Social` take a visitor's address from `X-Forwarded-For` only when the request comes from a proxy that the app names. Set the addresses of your proxies in the environment variable `PROXIES`, separated by commas, or in `Serving.proxies`. An app that receives the header and names no proxy says so once, and counts all visitors behind the proxy as one address.
- **Breaking: zstd request bodies.** `Http.content`, and what reads a body through it, refuses a zstd window over 8 MiB with status 413. The command `zstd` stays under it up to level 19; do not use `--ultra`, and use `--long=23` at most.
- **Breaking: `[...map]` in a `.ts` file.** It gives the pairs of a Map, and so does `Array.from(map)`; they gave its values, without an error. For the values write `[...map.values()]`. `Array.from(map, f)` is not in Vok yet: write `[...map].map(f)`. In a `.vok` file `[...map]` gives the values, as before.
- **Breaking: `--permission`.** `vok run --permission` stops with an error, since Vok has no permission model. Before, it took the option and blocked nothing. To hold code that you do not trust, use the isolation of your system, such as a container.
- **Breaking: a model field with the name of a union.** With `type Role = "viewer" | "editor"`, a field `role: Role` of `@vok/model` now refuses another text from a form or JSON. Before, only a union that was written in the field itself was checked.

## Performance
- **The vector code of the SDK.** On x86-64 Linux and Intel Macs, a program built with an installed toolchain now uses AVX2 and AVX-512 in the vector functions of the SDK, such as those of base64, text and math. The installed toolchains lacked this code. On one Linux computer with AVX-512, base64 was coded 6 to 30 times and decoded 20 to 170 times faster than with 0.5.2, by the size of the block. This code makes a program 16 to 60 KB larger.
- **Start of the `vok` command.** An installed `vok` starts more than 10 times sooner: `vok version` took 83 ms, and takes 7 ms. A cold build no longer waits for the disk to make its cache folders.
- **Short loops.** A program's speed no longer depends on where its shortest loops lie in memory; the same code could be up to a third slower.
- **JSON documents.** `parseDocument` reads a 13 KB document in 24 µs, from 32 µs.
- **Web serving.** On Linux with io_uring, connections that are ready together are read in one system call and answered in one.
- **VokDB.** One query with `GROUP BY` and `LIMIT` but no order, over 10 million rows, takes about a sixth of the CPU, and an `IN` list of up to 32 integers or times about a quarter of the time.
- **VokDB of an installed toolchain.** On x86-64 Linux and Intel Macs, its server now has the prepared loops for the common operators. They were missing, so each new query began in the slower interpreter. On the other systems a query still begins there, and its loops are compiled while it is used. `vok build --release --warmup COMMAND`, which did not link in an installed toolchain, puts them into your own program: it runs the program while COMMAND uses it.
- **Text search.** A search for any of up to four bytes reads 16 at a time.
- **Qwen4-35B-A3B in one chat.** One chat answers faster on a GPU that holds all of its experts.
- **CSV.** A file of short fields is read in less than half the time.
- **RSA signatures.** An RSA-2048 signature takes about half the time.
- **Fields of a class.** A loop that writes numbers to the fields of an object takes about half the time in a compiled TypeScript file.
- **Slices added to bytes.** `out += data.slice(a, b)` makes no buffer for the slice.
- **Division in a loop.** A loop that divides 64-bit integers again and again by a number that does not change there multiplies instead.
- **HTTP/2 replies.** A header that repeats on a connection is sent as a number: the headers of a small reply take 27 bytes in place of 191.
- **`COUNT(DISTINCT x)` with `GROUP BY` in VokDB.** The distinct values of a large group are counted on every thread, not on one.
- **A few rows of a large table in VokDB.** An `UPDATE` or `DELETE` of a few rows in a table of more than 100,000 rows no longer takes the path for large rewrites, which wrote and synced a file for each statement.

## Fixed
- **JavaScript that `vok` runs without compiling it.** Array patterns read every iterable: `const [a] = new Set([1])` gave `undefined`. A function with variables of its own in a `finally` block could give a wrong value. `true == Symbol()`, and `{ [key]: value }` in some functions, ended the program. Functions under computed keys have names, and symbols come after texts among the keys of an object. A loop over a `Map` or a `Set` that removes and adds items as it goes no longer ends early. In a `.js` or `.ts` file, `"abc".indexOf("a", -1)` counted the position from the end; a negative position is now 0, as in Node, also for `includes`, `startsWith` and `endsWith`. `parseFloat` reads a number of any length, `toPrecision`, `toExponential` and `toFixed` give the digits and the sign that Node gives, `NaN.toPrecision(2)` is `"NaN"`, and `JSON.stringify` writes values that are nested a few hundred levels deep. A loop over the characters of a long text with emoji takes time in proportion to its length, a date text with a number out of range gives an invalid date, and `toString(radix)` also writes numbers past 2^63.
- **Functions made in a `for` loop.** In `for (let i = 0; i < 3; i++) { fs.push(() => i); }` each function gave 3, the last value. They now give 0, 1 and 2, as in TypeScript. The same is true of `Task.spawn((): i64 => work(i))` in such a loop: every task got the last number. A loop with `for (const x of xs)` was right.
- **`push` whose result is used.** `const n = c.list.push(2);`, `const go = () => c.list.push(2);`, `ok ? a.push(1) : b.push(2)` and `m.get(k)?.push(5)` lost the item without an error when the list was in a field, in an element or in a map. The list now changes, and the result is its length, as in TypeScript. `m.get(k)!.push(5)`, which was refused, compiles.
- **Lost changes of module variables.** In `total[0] = put(7)`, `list.push(put(7))` and `record.n = both(7)`, where the left side is a module variable, the changes that the call made to that variable were lost without an error.
- **Lists that a call in an index changes.** In a loop, `r.list[r.put(3) & 3]`, where the call changes the same list, could give another value than the same line outside a loop.
- **Arguments and assignments that change each other.** `risky(r.plus(r.put(4)))` inside a `try` could pass a value from after the change. In `f().list[g()] += 1`, and with `++` and `??=`, `g` ran before `f`.
- **Calls after `?.` and in a spread.** In `two(total, f()?.a ?? 0)` and `num(w.n, { ...opts(), b: true })`, a change that the call made to `total` or `w.n` reached the value that was read before it. `b?.put(f()?.a ?? 0)` also ran `f` when `b` was `undefined`.
- **Order of a spread.** The fields of `...r` in a record are read where the spread stands. Before, a call in a later field could change them first.
- **What a statement reads before a call.** A number, a text or another value that a statement reads before a call now stays as it was read, also when the call changes a captured `let` or a field of the same object: in a literal, through an index, or as a length. `v[next()] = z.pop() ?? 0` runs `next` first, and `a.n += other()` writes to the object that `a` was before the call. JavaScript output does the same. One exception stays in native programs: a `Map`, or a record of more than six words, that a later argument changes, as in `g(r, f(r))`. Write `const before = r; g(before, f(r));`. For a list or a record this is the rule of Vok, where they are values: Node, where they are shared, shows the change.
- **Right programs that were refused.** These compile: `runs?.map(x => ...)?.join(" ")`, `c ? xs.map(f) : undefined`, a `?.` call of a method or a function value that returns nothing, `o?.f(o ?? c)`, `this.items.length = 0`, and `return this.items.pop() ?? -1;` in a class.
- **Markdown.** Markdown with unusual text takes time in proportion to its length.
- **Text added to a field.** In `this.out += f()`, a change that `f` made to the same field was mixed into the result. Such a line also no longer copies the whole text each time.
- **Lost changes in a loop.** A loop that changed a captured `let` and also read it by a method, as `s.length`, could lose every change. `v.push(a, b)` now finds `b` before it pushes `a`.
- **Breaking: a test file with no test.** A `.test.vok` file that has no `test(...)` call now fails with `no tests`. Before, it passed, also when it had a function named `testSomething` that nothing ran.
- **`vok test` of several files.** With an installed toolchain, `vok test` of two or more test files often failed at random with fault R014, and one of the files was not run. It now runs them all.
- **Debug builds of an installed toolchain.** `vok build --debug`, with or without `--release`, stopped with an error of clang for many programs.
- **Programs made with `--single-binary`.** Such a program also starts for an account without a home folder, as a service often is. If it finds no folder for its files, it says so and ends. Before, it answered as the `vok` command.
- **Server stop.** An app that is asked to stop (SIGTERM) closes its open WebSockets with code 1001 and ends. A WebSocket session that closes its own socket no longer ends with fault R014.
- **Stop of a TLS server.** A server with TLS that is stopped ends without fault R014.
- **Numbers from text.** `Number("0x1f")` is 31 and `Number("Infinity")` is `Infinity`; both were `NaN`. `(0).toFixed(20)` and `replaceAll("", "-")` no longer end the program.
- **Tasks that sleep equally long** wake in the order in which they began, on every system.
- **Forms of TypeScript that were refused.** These compile: `const a = [1], b = [2];`, a default for an optional field in a pattern (`const { n = 9 } = o`), the rest of a list (`const [first, ...others] = xs`), a pattern as the parameter of an arrow function (`({ a }) => a`), a comparing function with statements in `sort` (`(a, b) => { const d = a - b; return d; }`) or one that is given by its name (`xs.sort(byAge)`), `new Promise<void>(...)`, an optional parameter of an arrow function, and `process` and `fetch` in every file of a program, not only in the first.
- **Messages.** The errors for a `const` list that another place also holds, for an assignment to a static field and for `| 0` of an integer name the cause and the form to write. `vok live` says why it ended when the program did.
- **Callbacks that wait, in a page's JavaScript.** `xs.map(x => f(x))`, where `f` is a parameter, gave `[object Promise]` for each value. `reduce`, `toSorted` and `findLast` wait for their callback too. A function that hands such an `f` on, as `xs.filter(f)`, is now `async` there, as one that calls it.
- **A call in the index of a list, in a page's JavaScript.** `items[next()].pop();` called `next` twice.
- **Module instances in a page's JavaScript.** A `const w = new W();` at the top of a module stopped the script of a page as it loaded.
- **Experts split over several GPUs.** With `--ep`, which splits the experts of a model over several GPUs, some models of the DeepSeek kind could stop with a GPU error or answer wrongly. One GPU was right.
- **A GPU that other programs share.** With about 23 GB free on a 32 GB card, Qwen4-35B-A3B ended with "the weights do not fit this GPU". It now takes less room, with some experts in RAM if needed, and starts. If that is not enough, the message says how much memory is missing and which options help.
- **Pictures on an 8 GB GPU.** `vok llm serve` of Qwen4-35B-A3B with its four slots takes pictures on such a card. Before, it refused them for lack of room. Text answers of this model are up to about 5% slower on such a card, since the pictures need a part of its memory.
- **Long questions beside short ones.** `vok llm serve` prepares a large body, a picture and a stored chat beside the thread that answers, so a short question waits less.
- **Constant answers to a slow client.** Under `vok live` and `vok test`, a server that queued a constant (`Stream.writeQueued(b"...")`) to a client too slow to take it at once could stop with signal 11. Programs made with `vok build` were not affected.
- **Links between objects in JavaScript output** (the script of an app's page). When one object of a class refers to another in a field, a change of the first object copied the second one and broke the link, and objects that refer to each other stopped the script. Native programs were right.
- **Values that JavaScript output has read.** After `const x = v[0]; v[0].n = 9;`, `x.n` changed too, and a new value for a `let` that an arrow function uses could write over the old object. A value that was read now stays as it was. Native programs were right.
- **Ranges in JavaScript output.** `x.slice(0, 9)` of a list with three items stopped with R001. It now ends at the last item, as the reference says and as a native program does.
- **Joins and changes in VokDB. If you use VokDB, update.** Some joins on a primary key of several columns, and some joins and subqueries with a key that is `NULL`, could also use rows that do not match the condition. An `UPDATE` or `DELETE` could then change or remove other rows, without an error.
- **Agents and accounts of `@vok/ai` on an installed Vok.** A program that imports `@vok/ai/ai`, `@vok/ai/agent` or `@vok/ai/account` compiles; it stopped with "cannot import @vok/ai/netops/providers.json". `vok bench run ai/endpoint` works from an installation too.
- **A file that Python did not close.** What a Python program wrote to a file was lost, with no error, when it left `with` by `return`, `break` or `continue`, or ended before it closed the file. `with` now closes on each way out, and the files still open are written when the program ends. Functions given to `atexit.register` run.
- **`print` to a file in Python.** `print(..., file=f)` wrote to the screen and left the file empty. It now writes to the file, and `contextlib.redirect_stdout` works.
- **`readinto` and `recv_into` in Python.** They left the buffer full of zeros. They now fill it.
- **Pieces of `bytes` in Python.** A piece of one byte of 0x80 or more came out wrong from `split` and `partition`.
- **`gzip` in Python.** A program can write `.gz` files.
- **`finally` that throws.** In JavaScript, a `finally` block that throws while a `return` leaves its `try` ran two times.
- **SQLite of Python.** The SQLite that ships with the Python of Vok is Ubuntu's newest security version.
- **An app on a system without SQLite.** The todo samples of `vok init`, and each program that opens a SQLite file, stop with one line that says what to install; before, they stopped with fault R015 and a stack.
- **The sign-up page of `@vok/app`.** It no longer promises free credits: every app with passwords showed "Includes $1.00 in free credits". Build the app again and the line is gone. A line under the title appears only when the app sets `signUpNote`.
- **Forms with their own script.** The page client of `@vok/app` no longer sends a form whose `submit` event the page's own script takes.
- **Free space on CephFS.** `statFs` and `vok component add` work on a file system that does not count its free files. `statFs` gives -1 for a number that the file system does not know.
- **Leader of a storage cluster.** The servers of the file system in `fs/` choose a new leader also when their disks are slow to store a vote. Before, a cluster could stay without one.
- **Many file calls at once on Linux.** Very many file calls at once no longer stop the later ones.
- **Long texts in VokDB.** Some text functions take time in proportion to the length of the text.
- **Comparisons with a subquery in VokDB.** `NOT (x = ANY (SELECT ...))` and `x <> ALL (SELECT ...)` returned rows that they must not when the subquery held a NULL. They now answer as PostgreSQL does, and a subquery that reads the row around it is taken.
- **Totals in VokDB.** `GROUP BY ROLLUP(1, 2)`, `CUBE` and `GROUPING SETS` take the numbers of columns. With a constant in the select list, a subtotal could show that constant where it must show NULL, or be absent. `min` and `max` over a `FULL JOIN` could be empty for a group.
- **A query that fails in VokDB.** After a query that stopped at a row, for example with a division by zero, the session refused every later query. It now goes on.
- **A new primary in VokDB.** A voter now has more than half a second to answer in an election. Before, elections could fail again and again while the hosts of a cluster stopped for a second at a time.
- **Letters beyond ASCII in VokDB.** `ILIKE` and `~*` compare letters such as `É` and `é` without regard to case.
- **VokDB storage.** Rows that ended leave memory and disk: a table that keeps a fixed number of rows no longer grows by the day. A checkpoint of large texts stays within the memory limit. `vok db verify --dir DIR` reads a large stopped database with a bounded share of memory, and finds a damaged block in a column that allows `NULL`. An `INSERT ... SELECT` of few wide rows needs less memory.
- **TLS keys in memory.** The key-exchange, handshake, master and traffic secrets of a TLS connection are overwritten when they are no longer needed.
- **An object written in a call.** `console.log({ a: 1 })`, `console.log("user", { id: 1 })` and `console.log([])` compile. Before, they were refused with `E_INFERENCE` or `E_TYPE`.
- **Order of timers.** Callbacks of `setTimeout` run in the order of their times, and those of one time in the order in which they were made, also on a busy machine. Before, some could change places when several tasks waited.
- **A number that began as an integer.** In a `.ts` file, a variable, a field, an element, a parameter or a result that starts as an integer and later gets a number with a fraction keeps the fraction. Before, `let n = 1; n = Number("2.5");` left 2 in `n`, without an error. Some programs of this kind are refused now, or stop with a message: write the type `number`.
- **Maps in WebAssembly.** 0.5.2 refused to build a program that uses a `Map` with `vok build --wasm` ("a Wasm module has no runtime function"). It builds again.
- **`vok live` and a `let` of a module.** After its type changed, the new code counted as published and every read of it failed. The value now starts again from its initial value, and `vok live` says so.
- **`readdirSync`** gives the names sorted, as Node does.
- **Loops over a list, a Map or a Set that changes meanwhile.** In a `.ts` file such a loop, and a `forEach` that is a statement, now visit what the loop adds and leave out what it removes, also through a function that it calls or during an `await`, as in Node. Before, a loop could end after the first items, or stop with fault R001. A `forEach` in another place whose callback adds or removes an entry is an error that names the form to write. In a `.vok` file a loop over a Map or a Set still runs over what was there when it began.
- **Lists, Maps and Sets of a `.ts` file.** A callback takes the index and the list after the item, `reduce` needs no first value, and `sort()`, `toSorted()` and `join()` take no argument. `join` writes nothing for an empty item, and `NaN` is one key of a Map and one item of a Set: before, `m.get(NaN)` found nothing. `Map.forEach`, `Set.forEach`, `Math.sign`, `Math.fround` and `Math.clz32` are new.
- **`null` and an optional number.** `p.n === 3`, `r?.k === 0` and `map.get(k) === 1` compile when the number may be absent. A field `x?: T | null` can be asked for `null` and for `undefined`, each by its word.
- **Long conditions.** A function with a chain of 256 or more `&&`, `||` or `+` kept its variables on the heap and was slower. A VokDB query with thousands of terms could stop with fault R-40507.
- **Integer keys of a record.** In a `.ts` file, `Object.keys`, `Object.values` and `Object.entries` of a `Record` give the integer keys first, the smallest first, as in Node.
- **Breaking: a search for an object in a list.** In a `.ts` file, `includes`, `indexOf` and `lastIndexOf` with a record or a list found one with the same content, where Node finds only the same object. This is now an error that names the form to write. A search for an object of a class is as before.
- **Lists and trees of classes.** `while (at) { sum += at.value; at = at.next; }`, `if (node.next) { node.next.v = 1; }` in a `.ts` file, and a class field named `value` or `kind` behind an optional were refused. They now compile and do what TypeScript does.
- **The order of declarations.** A program could be refused with `type mismatch` and no file or line, since a record was checked before the types that it holds. A type that holds itself by value, which such an order could let pass, is now always an error.
- **The error of `JSON.parse`.** In a compiled `.ts` file, `e instanceof Error` and `e instanceof SyntaxError` are true for it, and `new URL` and `fetch` fail with a `TypeError`.
- **`Math.max` and `Math.min` with `NaN`.** They give `NaN` when one of the numbers is `NaN`, as in JavaScript.
- **Loops under a time limit.** A `while` loop that goes on by `continue` ends at the limit of `Task.bounded`.
- **`EXECUTE` that waits for a row in VokDB.** A prepared statement keeps its values while another connection holds the row. It failed with "there is no parameter $1".
- **Many changes before an ordered read in VokDB.** A read in the order of an index works after several hundred thousand changed rows in the same transaction. It was refused.
- **SVG paths.** `@vok/browser` draws a picture whose path has a number right after `Z`: the path ends there. Before, the program did not go on.
- **Small zstd frames.** Data that is made of many small zstd frames is read without delay.
- **`vok live` on a Mac with Apple's processor.** It waited for ever at its first build, and the program did not start. It now starts, and takes each change.
- **One save, one build.** `vok live` could build twice for one save of a file, and then ran the program without its optimization for longer.
- **The clean-up of the build cache.** On Linux it keeps the files of a program that still runs.
- **`parseFloat` of a long whole number.** In JavaScript that `vok` runs without compiling it, `parseFloat("745148748159408")` gave a negative number. It affected whole numbers from 140737488355328 to 15 digits.
- **`decimal.js` and `bignumber.js`.** The test suites of these two packages run on the engine of `vok`.

## Known limits
- **One list in two places.** In a compiled `.ts` file, `this.a = x; this.b = x;`, or `saved.push(cur)` in one method and `cur.push(n)` in another, makes two lists; Node has one. The same holds for `const t = s; s = { ...s, n: 1 }; s.xs.push(2);`: `t.xs` keeps its old items. The compiler does not find every such program. Keep the list in one place and read it from there, or make it a field of a class whose object you share.
- **A module list that its own new value shortens.** `g[1] = cut();`, where `cut` takes an item out of `g`, can stop with fault R001; 0.5.2 and Node give the value. Write `const v = cut(); g[1] = v;` when the place still exists.
- **A call that replaces the list it is given to.** In `this.xs.push(this.renew());`, where `renew` assigns a new list to `this.xs`, Node adds the item to the old list and a compiled `.ts` file to the new one, as in 0.5.2. The same holds for `this.rec.a += this.reset();`. Give the value a name first: `const v = this.renew(); this.xs.push(v);`.
- **Whole numbers that grow past 2^63.** `let h = 1;` that is doubled 70 times stops with fault R003, as in 0.5.2; Node goes on with a rounded number. Write the type `number`.
- **`[...xs, x]` as an argument, in the browser.** In code that Vok compiles to JavaScript, `send([...xs, "q"])` and `send(xs.concat(["q"]))` also put `"q"` into `xs` itself, as in 0.5.2. Give the new list a name first: `const next = [...xs, "q"]; send(next);`. Native programs are right.
- **A second `await` of one Promise.** In a compiled `.ts` file, `const p = load(); await p; await p;` stops at the second one with fault R014, as in 0.5.2; Node gives the value again. This is common where several functions wait for one configuration. Wait once and keep the value: `const config = await load();`, and use `config` in each of them.
- **A record that a loop took before an `await`.** In a compiled `.ts` file, `for (const r of this.rows) { await sleep(5); show(r.n); }` shows the old value when other code runs `this.rows[0].n = "A"` during the `await`: `r` is a copy. Node shows the new one; the compiler warns with `W_TWO_NAMES`. Read the item after the `await`: `for (let i = 0; i < this.rows.length; i++) { await sleep(5); show(this.rows[i].n); }`.
- **A loop that awaits over a field that a method replaces and another changes.** In a compiled `.ts` file, a class with `add(u) { this.users.push(u); }` and `remove(u) { this.users = this.users.filter((x) => x !== u); }`: `for (const u of this.users) { await send(u); }` goes on in the list that it began with, so a user that `add` brings during an `await` is left out; Node takes it. The same holds for a Map or a Set that a `reset()` replaces. 0.5.2 did the same without a word; now the compiler warns with `W_TWO_NAMES`. Use an index, `for (let i = 0; i < this.users.length; i++)`, or write `this.m.clear()` in `reset`.
- **A `.ts` file that Vok compiles takes a part of TypeScript.** Not in it, and refused with an error: `extends` of a class, `enum`, `keyof`, `x is T`, generators, `text.match(re)` (write `re.exec(text)`), `delete r[k]`, `Object.fromEntries`, `constructor(private x: number)`, and unions that are told apart by a field with another name than `kind`, such as `type`. [The page about TypeScript](../reference/typescript.md) says more.
- **Patterns that look ahead or behind.** `(?=...)`, `(?!...)`, `(?<=...)` and `(?<!...)` compile, and stop the program with a message when they are used, as in 0.5.2.
- **A list or a Map at the top of a file.** A function that works on a copy of it, or passes it on, can copy the whole value at each call, so a loop of such calls gets slow as the value grows. Keep the value in a field of a class: one test took 6 ms in place of 3,511 ms.
- **A `COMMIT` in VokDB that is refused.** In `READ COMMITTED`, on a server with several threads, a `COMMIT` can be refused after an `UPDATE` or `DELETE` when another session changes the same row at that moment, as in 0.5.2. Nothing is stored then: run the transaction again.
- **A very large statement in VokDB.** One statement that changes some hundred thousand to a million rows in a transaction is refused when the server has 8 GB of memory or less. Nothing is stored. Change the rows in parts.
- **An empty item in a pattern.** `const [a] = xs;` of an empty list stops with fault R001; in JavaScript `a` is `undefined`. Write `const a = xs.at(0);`.
- **`undefined` that is written in a record, under a spread.** A record does not remember whether a field was left out or was written as `undefined`. With `const o: O = { n: undefined };`, `{ n: 1, ...o }.n` is 1, in a `.vok` file and in a compiled `.ts` file; Node gives `undefined`. 0.5.2 gave 1 too. A field that is left out gives the same as in Node, and so does `{ ...d, n: maybe }`.
- **`null` in a `.ts` file, where no type says it.** The value of a type parameter (`function f<T>(x: T)`) and the item of a tuple with no written type (`[1, u.email]`) do not say whether they are `null` or `undefined`. `=== null` and `=== undefined` are both true there, and `console.log` and `${}` give `undefined`. Write the type (`const x: T | null = f(y);`), or ask with `== null`.
- **A callback that changes a later item.** In `list.forEach((x, i) => { list[i + 1] = 9; })`, and in `map`, `filter` and the other methods with a callback, the callback gets the later item as it was before the change; Node gives the new one. 0.5.2 is the same. Use a `for` loop with an index.
- **`charCodeAt` past the end of a text** gives -1, and Node gives `NaN`. `s[5]` past the end is an empty text, and Node gives `undefined`.
- **A spread of a `Record`.** `Object.keys({ ...r })` gives names that are not keys of `r`; `JSON.stringify({ ...r })` is right. Use `Object.keys(r)`.
- **A printed `Record`.** `console.log(r)` of a `Record` prints it as a Map, `Map(1) { 'b' => 1 }`; Node prints `{ b: 1 }`. 0.5.2 is the same. `JSON.stringify(r)` gives the keys in the order in which they were added; Node gives the integer keys first.
- **`-0` and `%o`.** `console.log(-0)` prints `0`; Node prints `-0`. `%o` leaves out the hidden fields that Node shows, such as `[length]`.
- **A list that a call in its index changes.** `r.list[r.put(3)]` reads the list as it was before the call; Node shows the change. 0.5.2 is the same. Write `const i = r.put(3);` and then `r.list[i]`.
- **`JSON.parse<T>(text)`** does not check the text against `T`. `const x: T = JSON.parse(text)` does.
- **Python.** Python support is a preview. It is of use on x86-64 Linux and on a Mac with an Intel processor only. Do not use it yet for work that writes important data. On a Mac with Apple's processor a program crashes at `open()`, `import os` or `import json`, and on ARM64 Linux it stops at `json`, `asyncio`, `sqlite3` or `hashlib`. `datetime.datetime.now()`, `today()`, `strptime()` and `fromisoformat()` do not exist yet. `time.gmtime()` and what calls it end the process, and a `wsgiref` server stops at its start. Do not open a Python server to the outside. On macOS `ssl` and `ctypes` do not import. On Windows most of the standard library does not import, `json`, `os` and `sqlite3` too: do not use Python there yet. Under `vok run`, `import requests`, `httpx`, `jinja2`, `packaging` and `attr` stop with `can't set attribute`, for a class of `typing.NamedTuple` does not work yet; `yaml` stops at a pattern. `urllib.request` and `ssl.create_default_context()` stop with `RecursionError`. 0.5.2 is the same. On x86-64 Linux `json`, `asyncio`, `sqlite3`, `http.client` over `http`, `click` and `rich` work. Reading a gzip file by line and `tarfile.open(path)` stop with `TypeError`; `read()` of gzip works, and `mode="r:"` opens a tar that is not compressed. For a request over HTTPS use `fetch` in a JavaScript or TypeScript program.
- **Files that Python did not close.** A `zipfile.ZipFile` that is not closed has no directory and cannot be opened: use `with` or `close()`. A file that is written and not closed is empty when the same program reads it back; it is written when the program ends. Nothing says so.
- **The global `WebSocket` and proxies in a JavaScript program.** In a JavaScript or TypeScript program that `vok run` runs without compiling it, `new WebSocket(...)` does not connect: it ends with an `error` event. `fetch` does not read the proxy variables such as `HTTP_PROXY`. The WebSocket connections of Vok's web apps work.
- **Benchmarks that need the source tree.** From an installation, `vok bench run` cannot measure `app/http`, `app/httparena`, `app/frameworks`, `app/hosts`, `app/todos`, `db/pgbench`, `db/olap`, `db/ssb`, `db/records`, `game/sprites` and `sdk/hot`. Use `bin/vok bench run` in a checkout of the sources. `vok bench list` and `show` work.
- **`interval` as a key in VokDB.** A `PRIMARY KEY` or `UNIQUE` column of type `interval` takes both `48 hours` and `2 days`; PostgreSQL refuses the second.
- **`null` in a printed list.** `console.log` of a list, and of a value that holds one, prints `[ undefined ]` where Node prints `[ null ]`; the same holds for the parameter of a `forEach` callback. `JSON.stringify` and a comparison of the item are right.
- **Order of fields.** `Object.keys`, `JSON.stringify` and `console.log` give the fields of a record in the order of its type.
- **Unions of texts in a list or a Map.** A field `role: Role` takes only the values of its union. The items of a `Role[]` and the values of a `Map<string, Role>` are not checked when they come from JSON or from a `string`: check them in your code.
- **`regclass` in a function of SQL.** In a function with a parameter `r regclass`, `WHERE oid = r` finds no row when the caller writes `'t'::regclass`. Give the parameter the type `oid`, or pass the name as a text.
- **The text of a model can differ from run to run.** `vok llm serve` computes the requests of several users together, and the rounding depends on how many there are, so two tokens that are almost equal can change places. Drafts change the number too; `--drafts 0` switches them off.
- **DeepSeek 4 on several cards.** The split over cards (`--ep`) is tested with a small model on one card that plays the part of four. It has not been run on several real cards.
- **HTTP/3 on Windows.** Only the first thread of a server serves HTTP/3 there; the other threads say so in one line. HTTPS is served by all.
