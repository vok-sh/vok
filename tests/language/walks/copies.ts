// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A loop over a copy runs over the copy, whatever walks it; one over a list goes on in it when what holds the list is given another value; and
// a value built from the one it takes the place of shares nothing with it.
type State = { xs: string[]; n: number };
type Rec = { list: number[]; a: number };
function replaced(): void {
  let s: State = { xs: ["a", "b", "c"], n: 0 }; const add = (x: string): void => { s.xs.push(x); }; const clear = (): void => { s = { xs: [], n: 1 }; };
  let t = ""; for (const x of s.xs) { t += x; clear(); } add("z"); console.log("whole", t, s.xs.join(""), s.n);
  for (const x of s.xs) { t += x; if (s.xs.length < 4) { add(x + x); } } console.log("grown", t, s.xs.length);
}
let held: State = { xs: ["a", "b", "c"], n: 0 };
function reset(): void { held = { xs: [], n: 1 }; }
class Deep {
  a: { b: { xs: number[] } } = { b: { xs: [1, 2, 3] } };
  clear(): void { this.a = { b: { xs: [] } }; }
  inner(): void { this.a.b = { xs: [] }; }
  run(): string { let t = ""; for (const x of this.a.b.xs) { t += x; this.clear(); } this.a = { b: { xs: [4, 5] } }; for (const x of this.a.b.xs) { t += x; this.inner(); } return t; }
}
function twice(): void {
  const l = ["a", "b"]; const add = (): void => { if (l.length < 5) { l.push("z"); } }; const both = (): void => { add(); add(); }; const run: (() => void)[] = []; run.push(add);
  let t = ""; for (const x of l) { t += x; both(); } console.log("named", t); l.length = 1; t = ""; for (const x of l) { t += x; for (const f of run) { f(); } } console.log("kept", t);
}
class Holder {
  rec: Rec = { list: [1, 2], a: 0 }; ns: number[] = [7];
  run(): void { this.rec = { ...this.rec, a: this.ns[0] ?? 0 }; this.rec.list.splice(0, 1); this.ns.push(1); console.log("field", JSON.stringify(this.rec), this.ns.length); }
}
// The body changes the list, and it or a method that it calls gives the field another one.
class Renewed {
  xs: number[] = [1, 2, 3]; rec: Rec = { list: [7, 8], a: 0 };
  renew(): number { this.xs = this.xs.filter((x) => x > 1).map((x) => x - 1); return this.xs.length; }
  pushed(): string { let t = ""; for (const x of this.xs) { t += x; this.renew(); this.xs.push(9); } return `${t} ${this.xs.join("")}`; }
  item(): string { let t = ""; for (const x of this.xs) { t += x; const k = this.renew(); if (k < this.xs.length) { this.xs[k] = 7; } } return `${t} ${this.xs.length}`; }
  itself(): string { let t = ""; for (const x of this.xs) { t += x; this.xs = [...this.xs, x].slice(-4); this.xs.push(5); } return `${t} ${this.xs.join("")}`; }
  held(): string { let t = ""; for (const x of this.rec.list) { t += x; this.rec = { list: [x], a: x }; this.rec.list.push(1); } return `${t} ${this.rec.list.join("")}`; }
}
export function main(): void {
  const xs = ["a", "b", "c", "d"]; let out = "";
  for (const [i, x] of [...xs].entries()) { out += `${i}${x} `; xs.splice(0, 1); } console.log("entries", out, xs.length);
  xs.push("a", "b", "c"); out = ""; for (const i of [...xs].keys()) { out += i; xs.pop(); } console.log("keys", out, xs.length);
  xs.push("a", "b"); out = ""; for (const x of [...xs, "q"].values()) { out += x; xs.push("w"); } console.log("values", out, xs.length);
  out = ""; for (const [i, x] of Array.from(xs).entries()) { out += `${i}${x} `; xs.push(x); } console.log("from", out, xs.length);
  const names = new Set(["a", "b"]); out = ""; for (const [i, k] of [...names].entries()) { out += `${i}${k} `; names.delete("b"); names.add(`n${i}`); } console.log("set", out, names.size);
  replaced();
  out = ""; for (const x of held.xs) { out += x; reset(); } console.log("module", out, held.xs.length);
  console.log("deep", new Deep().run());
  twice();
  console.log("renewed", new Renewed().pushed(), new Renewed().item(), new Renewed().itself(), new Renewed().held());
  let s: State = { xs: ["a"], n: 0 }; s = { ...s, n: 1 }; s.xs.push("b"); console.log("spread", JSON.stringify(s));
  new Holder().run();
  const ns: number[] = [1, 2.5]; console.log("numbers", [9, ...ns].join(","), [-1, 3].concat(ns, [4]).join(","), [...ns, 9].join(","));
}
main();
