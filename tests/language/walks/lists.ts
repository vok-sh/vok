// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Loops over a list that a function changes while they run: the loop reads the list as it is on each turn, and goes on in the list that it
// began with when the variable is given another one.
let seed: number = 11; const rnd = (n: number): number => { seed = (seed * 1103515245 + 12345) % 2147483648; return Math.floor(seed / 65536) % n; };
class Lists {
  list: number[] = []; left = 60; out: string[] = [];
  change(): void {
    const act = rnd(12); const k = rnd(100);
    if (act < 4 && this.left > 0) { this.left -= 1; this.list.push(k); }
    else if (act === 4) { this.list.pop(); } else if (act === 5) { this.list.shift(); } else if (act === 6 && this.left > 0) { this.left -= 1; this.list.unshift(k); }
    else if (act === 7) { this.list.splice(rnd(5), 1); } else if (act === 8 && this.left < 5) { this.list.length = 0; }
  }
  twice(): void { this.change(); if (rnd(2) === 0) { this.change(); } }
  walk(): void { for (const x of this.list) { this.out.push("" + x); this.twice(); } }
}
const todo = [3]; const names: [string, number][] = [["a", 2]]; let queue: number[] = [1, 2]; let shown: number[] = [1, 2, 3]; let total = 0; const cut = [1, 2, 3, 4, 5];
function more(x: number): void { if (x > 0) { todo.push(x - 1); } }
function deeper(x: number): void { more(x); }
function named(n: number): void { if (n > 0) { names.push(["b", n - 1]); } }
function add(x: number): void { queue.push(x); }
function reset(): void { queue = []; }
function handle(x: number): void { total += x; }
function replace(): void { shown = [9]; }
function drop(): void { cut.splice(0, 1); }
function ones(n: number): number[] { const out: number[] = []; for (let i = 0; i < n; i++) { out.push(1); } return out; }
export function main(): void {
  for (let round = 0; round < 200; round++) {
    const l = new Lists(); for (let i = 0; i < 6; i++) { l.list.push(i); } l.walk(); console.log(l.out.join(","), "|", l.list.join(","));
  }
  let n = 0; for (const x of todo) { n += 1; deeper(x); } console.log(n, todo.join(","));
  n = 0; for (let i = 0; i < todo.length; i++) { n += 1; if (todo.length < 9) { more(todo[i]); } } console.log(n, todo.length);
  let text = ""; for (const [k, v] of names) { text += k + v; named(v); } console.log(text);
  add(3); for (const x of queue) { handle(x); } reset(); add(4); for (const x of queue) handle(x); console.log(total, queue.length);
  text = ""; for (const x of shown) { text += x; replace(); } console.log(text, shown.length);
  text = ""; for (const x of cut) { text += x; if (x === 1) { drop(); } } console.log(text, cut.length);
  const own = [3]; const visit = (x: number): void => { if (x > 0) { own.push(x - 1); } }; n = 0;
  for (const x of own) { if (x === 1) { continue; } n += 1; visit(x); if (n > 10) { break; } } console.log(n, own.length);
  let turned = [1, 2, 3]; const turn = (): void => { turned = [7, 8, 9, 10]; }; text = "";
  for (const x of turned) { text += x; if (x === 1) { turn(); } } console.log(text, turned.join(","));
  const out = ones(4); n = 0; for (const x of out) { n += ones(x + 1).length; } console.log(n, out.length);
}
main();
