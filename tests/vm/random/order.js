// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Random programs of promises, async functions and generators that run at once: `order.js SEED COUNT [ONLY]` prints the order of their steps.
const [seed, count, only] = process.argv.slice(2).map(Number);
let state = seed * 7919 + 1;
const rnd = () => { state = (state + 0x6D2B79F5) | 0; let t = Math.imul(state ^ (state >>> 15), 1 | state); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const pick = (a) => a[Math.floor(rnd() * a.length)]; let mark = 0, depth = 0;
const say = () => `log(${++mark});`;
const value = () => pick([() => `${++mark}`, () => `Promise.resolve(${++mark})`, () => `Promise.reject(${++mark})`, () => `thenable(${++mark})`, () => `later(${++mark})`, () => `(async () => { ${say()} return ${++mark}; })()`, () => `new Promise((ok, no) => { ${say()} ${pick(["ok", "no", "ok(thenable(1)); no", "queueMicrotask(() => ok(2)); void "])}(${++mark}); })`, () => `(async () => { throw ${++mark}; })()`,
  () => `Promise.${pick(["all", "race", "any", "allSettled"])}([${Array.from({ length: Math.floor(rnd() * 3) }, value).join(", ")}])`, () => depth < 2 ? `(${chain()})` : "7", () => `bad(${++mark})`, () => `Promise.try(() => ${++mark})`, () => `gen(${++mark}).next()`, () => `p`])();
const fn = () => pick([() => `(v) => { log("v", v); return ${value()}; }`, () => `(v) => { log("v", v); throw ${++mark}; }`, () => `async (v) => { log("v", v); await ${value()}; ${say()} return v; }`, () => "undefined", () => `(v) => v`])();
function chain() { depth++; let s = value(); for (let i = Math.floor(rnd() * 3) + 1; i > 0; i--) s = `Promise.resolve(${s})` + pick([() => `.then(${fn()})`, () => `.then(${fn()}, ${fn()})`, () => `.catch(${fn()})`, () => `.finally(${fn()})`])(); depth--; return s; }
function body(level) {
  let s = ""; for (let i = Math.floor(rnd() * 4) + 1; i > 0; i--) s += pick([say, say, () => `log("a", await ${value()});`, () => `await ${value()};`, () => `${chain()}.then((v) => log("c", v), (e) => log("r", e));`, () => `queueMicrotask(() => ${say().slice(0, -1)});`,
    () => level > 1 ? say() : `try { ${body(level + 1)} } catch (e) { log("e", e); } finally { ${pick(["", body(level + 1)])} }`, () => `for await (const v of ${pick([`[${value()}, ${value()}]`, `gen(${++mark})`, `[1, 2].values()`])}) { log("f", v); ${pick(["", "break;", say(), "if (v > 1) continue; log('g');"])} }`,
    () => level > 1 ? say() : `for (let i = 0; i < 2; i++) { ${body(level + 1)} }`, () => `process.nextTick(() => ${say().slice(0, -1)});`, () => `setImmediate(() => ${say().slice(0, -1)});`, () => `const g = gen(${++mark}); g.next().then((r) => log("n", r.value, r.done)); g.return(${value()}).then((r) => log("q", r.value, r.done), (e) => log("t", e)); g.next().then((r) => log("m", r.done), (e) => log("u", e));`.replaceAll("const g ", "var g ")])();
  return s;
}
const HEAD = `const thenable = (v) => ({ then(ok) { log("then", v); ok(v); } }); const bad = (v) => ({ get then() { log("get", v); throw v; } }); const later = (v) => new Promise((ok) => queueMicrotask(() => queueMicrotask(() => ok(v))));
async function* gen(v) { log("start", v); try { yield v; yield Promise.resolve(v + 1); yield* [v + 2, Promise.resolve(3)]; } catch (e) { log("in", e); } finally { log("end", v); await null; log("ended", v); } return v; } const p = Promise.resolve("p");`;
process.on("unhandledRejection", () => {}); process.on("uncaughtException", (e) => console.log("uncaught", e && e.name));
(async () => {
  for (let i = 0; i < count; i++) {
    mark = 0; const tasks = Array.from({ length: 1 + Math.floor(rnd() * 3) }, () => `(async () => { ${body(0)} })().then(() => log("done"), (e) => log("failed", e));`);
    const text = `${HEAD}\n${tasks.join("\n")}`; if (only >= 0 && i !== only) continue; if (only >= 0) console.log(tasks.join("\n"));
    const out = []; const show = (v) => v instanceof Error ? v.name : Array.isArray(v) ? "[" + v.map(show) + "]" : v && typeof v === "object" ? (v.constructor === Promise ? "promise" : "{" + Object.keys(v).map((k) => k + ":" + show(v[k])) + "}") : String(v);
    try { new Function("log", text)((...a) => { if (out.length < 200) out.push(a.map(show).join(" ")); }); } catch (e) { out.push("throws " + e.name + (e.name === "SyntaxError" ? e.message : "")); }
    for (let k = 0; k < 20; k++) await new Promise((ok) => setImmediate(ok));
    console.log(i + " " + out.join(", "));
  }
})();
