// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Random module graphs with cycles: `modules.js SEED COUNT [ONLY]` writes each graph to a folder, imports it, and prints what its modules saw.
const fs = require("fs"), os = require("os"), path = require("path"); const { pathToFileURL } = require("url");
const [seed, count, only] = process.argv.slice(2).map(Number);
let state = seed * 7919 + 1;
const rnd = () => { state = (state + 0x6D2B79F5) | 0; let t = Math.imul(state ^ (state >>> 15), 1 | state); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const pick = (a) => a[Math.floor(rnd() * a.length)], upTo = (n) => Math.floor(rnd() * (n + 1));
const NAMES = ["a", "b", "c", "d", "default", "e x"];
function graph() {
  const n = 2 + upTo(4), exports = [];
  const kinds = Array.from({ length: n }, () => { const own = {}; for (const x of ["a", "b", "c", "d"]) if (rnd() < 0.5) own[x] = pick(["let", "const", "var", "function", "class", "gen", "as"]); if (rnd() < 0.5) own.default = pick(["value", "function", "named", "class", "arrow", "as"]); return own; });
  return Array.from({ length: n }, (_, m) => {
    const own = kinds[m]; let head = "", text = "", tail = ""; const seen = [];
    const other = () => Math.floor(rnd() * n), file = (k) => `"./m${k}.mjs"`; const nameOf = (k) => { const l = Object.keys(kinds[k]); return l.length && rnd() < 0.97 ? pick(l) : "zz"; };
    for (let i = upTo(3) + (m ? 0 : 1); i > 0; i--) {
      const k = other(), id = `i${m}_${i}`; const w = rnd();
      if (w < 0.35) { const x = nameOf(k); head += `import { ${x} as ${id} } from ${file(k)};\n`; seen.push(id); } else if (w < 0.6) { head += `import * as ${id} from ${file(k)};\n`; seen.push(id, `${id}.a`, `${id}.default`, `Object.keys(${id}).join()`, `"b" in ${id}`, `Object.isFrozen(${id})`, `${id}[Symbol.toStringTag]`); }
      else if (w < 0.7 && kinds[k].default) { head += `import ${id} from ${file(k)};\n`; seen.push(id); } else if (w < 0.8) head += `import ${file(k)};\n`;
      else if (w < 0.88) head += `export * from ${file(k)};\n`; else if (w < 0.94) head += `export * as ns${i} from ${file(k)};\n`; else { const x = nameOf(k); head += `export { ${x} as r${i} } from ${file(k)};\n`; }
    }
    const look = () => seen.length ? `see("${m}", () => ${pick(seen)});\n` : `log("${m}");\n`;
    const write = () => { const x = pick(Object.keys(own).filter((k) => own[k] === "let" || own[k] === "var" || own[k] === "function").concat("")); return x ? `see("${m}w", () => ${x} = [typeof ${x}, ${upTo(9)}]);\n` : ""; };
    const await1 = () => rnd() < 0.12 ? "await null;\n" : "";
    text += look();
    for (const [x, k] of Object.entries(own)) {
      if (x === "default") text += k === "value" ? `export default [${m}, "v"];\n` : k === "function" ? `export default function () { return ${m}; }\n` : k === "named" ? `export default function nm() { nm = 5; return typeof nm; }\nsee("${m}n", () => nm.name);\n` : k === "class" ? `export default class { static s = ${m}; }\n` : k === "arrow" ? `export default () => ${m};\n` : `let dd = ${m}; export { dd as default }; dd++;\n`;
      else text += k === "function" ? `export function ${x}() { return "${x}${m}"; }\n` : k === "gen" ? `export async function* ${x}() {}\n` : k === "class" ? `export class ${x} { static v = "${x}${m}"; }\n` : k === "as" ? `let l_${x} = "${m}"; export { l_${x} as ${x}, l_${x} as "x ${x}" }; l_${x} += "+";\n` : `export ${k} ${x} = ${pick([`"${x}${m}"`, `(() => "${m}")`, `[${m}]`, "undefined"])};\n`;
      text += rnd() < 0.4 ? look() : ""; text += await1(); if (rnd() < 0.3) text += write();
    }
    if (rnd() < 0.05) text += `throw new RangeError("m${m}");\n`;
    if (rnd() < 0.25 && seen.length) text += `see("${m}s", () => { ${pick(seen.filter((x) => !x.includes("(") && !x.includes('"') && !x.includes("[")))} = 1; });\n`;
    if (rnd() < 0.2) text += `later(() => import(${file(other())}).then((v) => log("${m}d", Object.keys(v).join()), (e) => log("${m}d", e.name)));\n`;
    for (let i = upTo(2); i > 0; i--) text += look() + write();
    const all = Object.keys(own).filter((x) => x !== "default" || own[x] === "named").slice(0, 2); text += `later(() => { ${seen.slice(0, 4).map((x) => `see("${m}l", () => ${x});`).join(" ")} });\n`;
    return head + text;
  });
}
const root = fs.mkdtempSync(path.join(os.tmpdir(), "graphs-")); let out = [];
const show = (v, deep = 0) => { try { return typeof v === "function" ? (/^class/.test(v) ? "class " : "function ") + v.name + ("s" in v ? v.s : "") : Array.isArray(v) ? "[" + v.map((x) => show(x, 1)) + "]" : v && typeof v === "object" ? (v[Symbol.toStringTag] === "Module" ? "module" : "object") + (deep ? "" : "{" + Reflect.ownKeys(v).map((k) => { let s; try { s = show(v[k], 1); } catch (e) { s = "!" + e.name; } return String(k) + ":" + s; }) + "}") : String(v); } catch (e) { return "!" + e.name; } };
let laters = []; globalThis.log = (...a) => { if (out.length < 200) out.push(a.map((x) => show(x)).join(" ")); }; globalThis.see = (who, f) => { let s; try { s = show(f()); } catch (e) { s = "!" + e.name; } globalThis.log(who, s); }; globalThis.later = (f) => laters.push(f);
process.on("unhandledRejection", () => {});
// When import() tells of a failure is the host's choice: the other modules of the graph end first.
const settled = async () => { for (let k = 0; k < 20; k++) await new Promise((ok) => setImmediate(ok)); };
// V8's SourceTextModule::FetchStarExports diverges from ECMA-262 §16.2.1.6.3 / §16.2.1.12 in two ways:
// 1. It drops ambiguous star exports from a module's export table instead of propagating "ambiguous" to callers
//    that `export *` from it alongside a concrete exporter.
// 2. Each `export * as ns from ...` creates its own cell, so star-reexporting two declarations for the same
//    target module namespace falsely reports "ambiguous" instead of matching `{ [[Module]], [[BindingName]]: namespace }`.
function v8StarAmbiguityBug(files) {
  const local = [], indirect = [], stars = [], allNames = new Set();
  for (let m = 0; m < files.length; m++) {
    const loc = new Map(), ind = new Map(), st = [];
    for (const line of files[m].split("\n")) {
      let r;
      if ((r = /^export \* from "\.\/m(\d+)\.mjs";/.exec(line))) st.push(Number(r[1]));
      else if ((r = /^export \* as (\w+) from "\.\/m(\d+)\.mjs";/.exec(line))) { ind.set(r[1], [Number(r[2]), "*"]); allNames.add(r[1]); }
      else if ((r = /^export \{ (\S+) as (\w+) \} from "\.\/m(\d+)\.mjs";/.exec(line))) { ind.set(r[2], [Number(r[3]), r[1]]); allNames.add(r[2]); }
      else if ((r = /^export (?:let|const|var|class|function|async function\*) (\w+)/.exec(line))) { loc.set(r[1], `${m}:${r[1]}`); allNames.add(r[1]); }
      else if ((r = /^let (l_\w+) = .*?; export \{ \1 as (\w+), \1 as "([^"]+)" \};/.exec(line))) { loc.set(r[2], `${m}:${r[1]}`); loc.set(r[3], `${m}:${r[1]}`); allNames.add(r[2]); allNames.add(r[3]); }
    }
    local.push(loc); indirect.push(ind); stars.push(st);
  }
  const resolve = (m, name, seen, perDeclNamespace = false) => {
    if (name === "*") return `${m}:*`;
    const key = `${m}:${name}`;
    if (seen.has(key)) return null;
    seen.add(key);
    if (local[m].has(name)) return local[m].get(name);
    if (indirect[m].has(name)) {
      const [k, n] = indirect[m].get(name);
      if (n === "*") return perDeclNamespace ? `${m}:${name}:*` : `${k}:*`;
      return resolve(k, n, seen, perDeclNamespace);
    }
    if (name === "default") return null;
    let found = null;
    for (const k of stars[m]) {
      const r = resolve(k, name, seen, perDeclNamespace);
      if (r === "ambiguous") return "ambiguous";
      if (r !== null) {
        if (found !== null && found !== r) return "ambiguous";
        found = r;
      }
    }
    return found;
  };
  for (let m = 0; m < files.length; m++) {
    if (!stars[m].length) continue;
    for (const name of allNames) {
      if (name === "default" || local[m].has(name) || indirect[m].has(name)) continue;
      const spec = resolve(m, name, new Set(), false);
      if (spec !== "ambiguous") {
        if (spec !== null && resolve(m, name, new Set(), true) === "ambiguous") return true;
        continue;
      }
      let hasAmb = false; const concrete = new Set();
      for (const k of stars[m]) {
        const r = resolve(k, name, new Set(), false);
        if (r === "ambiguous") hasAmb = true;
        else if (r !== null) concrete.add(r);
      }
      if (hasAmb && concrete.size === 1) return true;
    }
  }
  return false;
}
(async () => {
  for (let i = 0; i < count; i++) {
    const files = graph(); if (only >= 0 && i !== only) continue; if (v8StarAmbiguityBug(files)) continue; const folder = path.join(root, String(i)); fs.mkdirSync(folder); files.forEach((t, k) => fs.writeFileSync(path.join(folder, `m${k}.mjs`), t)); if (only >= 0) files.forEach((t, k) => console.log(`--- m${k}.mjs\n${t}`));
    out = []; laters = []; try { const v = await import(pathToFileURL(path.join(folder, "m0.mjs")).href); log("got", v); for (const f of laters.splice(0)) await f(); log("then", v); } catch (e) { await settled(); out.push("throws " + (e && e.name)); }
    try { await import(pathToFileURL(path.join(folder, `m${files.length - 1}.mjs`)).href); log("last"); } catch (e) { await settled(); out.push("last throws"); }
    console.log(i + " " + out.join(", "));
  }
  fs.rmSync(root, { recursive: true, force: true });
})();
