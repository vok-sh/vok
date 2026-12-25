// A loop over `[...xs]`, `Array.from(xs)` or `[...m.keys()]` runs over the copy: what its body, or a function that it calls, adds is not met (compiler/syntax.vok freshItems).
function made(): Map<number, number> { const m = new Map<number, number>(); m.set(1, 10); m.set(2, 20); return m; }
function some(): Set<number> { const s = new Set<number>(); s.add(1); s.add(2); return s; }
function a1(): void { let m = made(); let t = 0; let o = ""; for (const k of [...m.keys()]) { t += 1; if (t > 9) { break; } o += `${k} `; m.delete(k); m.set(k + 10, 1); } console.log("spread keys", o); }
function a2(): void { let m = made(); let t = 0; let o = ""; for (const v of [...m.values()]) { t += 1; if (t > 9) { break; } o += `${v} `; m.set(v + 10, v + 1); } console.log("spread values", o); }
function a4(): void { let m = made(); let t = 0; let o = ""; for (const [k, v] of [...m.entries()]) { t += 1; if (t > 9) { break; } o += `${k}:${v} `; m.set(k + 10, 1); } console.log("spread entries", o); }
function a5(): void { let m = made(); let t = 0; let o = ""; for (const k of Array.from(m.keys())) { t += 1; if (t > 9) { break; } o += `${k} `; m.set(k + 10, 1); } console.log("from keys", o); }
function a6(): void { let s = some(); let t = 0; let o = ""; for (const k of [...s]) { t += 1; if (t > 9) { break; } o += `${k} `; s.add(k + 10); } console.log("spread set", o); }
function a7(): void { let s = some(); let t = 0; let o = ""; for (const k of Array.from(s)) { t += 1; if (t > 9) { break; } o += `${k} `; s.add(k + 10); } console.log("from set", o); }
function a8(): void { let s = some(); let t = 0; let o = ""; for (const k of [...s.values()]) { t += 1; if (t > 9) { break; } o += `${k} `; s.delete(2); } console.log("spread set delete", o); }
function a9(): void { let xs = [1, 2]; let t = 0; let o = ""; for (const x of [...xs]) { t += 1; if (t > 9) { break; } o += `${x} `; xs.push(x + 10); } console.log("spread list", o); }
function b1(): void { let xs = [1, 2]; let t = 0; let o = ""; for (const x of xs.slice()) { t += 1; if (t > 9) { break; } o += `${x} `; xs.push(x + 10); } console.log("slice", o); }
function b2(): void { let m = made(); const keys = [...m.keys()]; let t = 0; let o = ""; for (const k of keys) { t += 1; if (t > 9) { break; } o += `${k} `; m.set(k + 10, 1); } console.log("named copy", o); }
function b3(): void { let m = made(); let o = ""; [...m.keys()].forEach((k) => { o += `${k} `; m.set(k + 10, 1); }); console.log("spread forEach", o); }
a1(); a2(); a4(); a5(); a6(); a7(); a8(); a9(); b1(); b2(); b3();
function grown(): void { let xs = [1, 2]; let o = ""; const add = (x: number): void => { if (xs.length < 9) { xs.push(x + 10); } }; for (const x of [...xs]) { o += `${x} `; add(x); } console.log("by a call", o, xs.length); }
class Bag { items: number[] = [1, 2]; seen = new Map<number, number>([[1, 1]]); add(x: number): void { if (this.items.length < 9) { this.items.push(x); this.seen.set(this.items.length, x); } }
  walk(): string { let o = ""; for (const x of [...this.items]) { o += `${x} `; this.add(x + 10); } for (const k of Array.from(this.seen.keys())) { o += `k${k} `; this.add(k); } return o; } }
function live(): void { let xs = [1, 2]; let o = ""; for (const x of xs) { o += `${x} `; if (xs.length < 5) { xs.push(x + 10); } } console.log("no copy", o); }
grown(); console.log("fields", new Bag().walk()); live();
