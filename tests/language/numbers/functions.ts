// Integers in functions, classes, defaults and results that a later store makes numbers.
const half = 2.5;
function local(): void { let m = 0; m = half; console.log(m); const o = { n: 0 }; o.n += half; console.log(o.n); }
function captured(): void { let m = 0; const add = () => { m += half; }; add(); add(); console.log(m); }
function items(): void { const xs = [0, 0]; xs[0] = half; xs.push(half); console.log(xs[0], xs[2], xs.length); }
function largest(xs: number[]) { let best = 0; for (const x of xs) { if (x > best) { best = x; } } return best; }
function given(n = 0): number { return n; }
function twice(n = 0) { return n * 2; }
function scale(x: number, by = 1) { return x * by; }
function early(c: boolean) { if (c) { return 0; } return 2.5; }
function pick(k: string) { if (k === "a") { return 1; } if (k === "b") { return -2; } return 0.25; }
function find(xs: number[], v: number) { for (let i = 0; i < xs.length; i++) { if (xs[i] === v) { return i; } } return -1; }
class Point { x = 0; y = 0; }
class Mean { total = 0; count = 0; add(v: number) { this.total = this.total + v; this.count++; } mean() { return this.total / this.count; } }
class Top { items = new Map<string, number>(); top = 0; put(k: string, v: number) { this.items.set(k, v); if (v > this.top) { this.top = v; } } }
function made() { return { n: 0 }; }
type Rows = { items: { n: number }[] };
local(); captured(); items(); console.log(largest([1.5, 0.5]));
console.log(given(half), given(), twice(half), twice(), scale(2), scale(2, 0.5));
console.log(early(true), early(false), pick("a"), pick("b"), pick("c"));
const values = [1.5, 2.5]; console.log(values[find(values, 2.5)], find(values, 9));
const p = new Point(); p.x = 1.5; p.y = 2; console.log(p.x, p.y);
const m = new Mean(); m.add(1.5); m.add(2); console.log(m.total, m.count, m.mean());
const t = new Top(); t.put("a", 0.75); console.log(t.top, t.items.get("a"));
const o = made(); o.n = half; console.log(o.n);
const s = { best: 0, at: 0 }; [0.5, 2.5].forEach((v, i) => { if (v > s.best) { s.best = v; s.at = i; } }); console.log(s.best, s.at);
const rows: Rows = JSON.parse('{"items":[{"n":1.5},{"n":2}]}'); let sum = 0; for (const row of rows.items) { sum += Number(row.n); } console.log(sum);
// An integer and a number in one choice, in one list and in the results of one function, whichever comes first.
function clamp(v: number, low = 0, high = 1) { return v < low ? low : v > high ? high : v; }
function limit(xs: number[], top: number) { const n = xs.length; if (n > top) { return n; } return top; }
function sign(v: number) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
const n = values.length; const choice = half > 9 ? n : half; const mixed = [n, half];
console.log(clamp(0.3), clamp(2.5, 0, 2.25), clamp(-1), limit(values, 0.5), limit(values, 9.5), choice, mixed);
console.log("abc"[sign(half)], sign(-half) + n, half > 9 ? half : n);
// A field written after a spread, also with a fraction: each property of that name is a number.
const plain = { n: 0, k: 1 }; const copy = { ...plain, n: 1.5 }; console.log(copy.n, copy.k, plain.n);
let state = { x: 0, y: 0 }; state = { ...state, x: 0.5 }; state = { ...state, y: state.x * 3 }; console.log(state);
function moved(s: { x: number; y: number }, by: number) { return { ...s, x: s.x + by }; } console.log(moved(state, 0.25));
const part = Number("2.5"); const base = { a: 1, b: 2 }; const later = { ...base, b: part }; console.log(later, later.b + later.a);
