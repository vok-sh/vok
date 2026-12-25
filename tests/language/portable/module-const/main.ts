// A `const` at the top of a file fixes the name only: a loop reads what any function changed in it, on each turn.
const m = new Map<string, number>(); const st = new Set<number>(); const xs: number[] = []; const o = { n: 0, list: [0] };
class Box { n = 0; items: number[] = []; add(x: number): void { this.n += 1; this.items.push(x); } }
const box = new Box(); const deep = new Map<string, number[]>([["a", []]]);
function inner(x: number): void { m.set("k" + x, x); st.add(x); xs.push(x); o.n += 1; o.list.push(x); box.add(x); deep.get("a")!.push(x); }
function outer(x: number): void { inner(x); }
const arrow = (x: number): void => { outer(x); };
class Filler { fill(x: number): void { arrow(x); } }
const filler = new Filler();
function show(): string { return [m.size, st.size, xs.length, o.n, o.list.length, box.n, box.items.length, deep.get("a")!.length].join(","); }
for (const x of [1, 2]) { filler.fill(x); console.log(m.size, st.size, xs.length, o.n, o.list.length, box.n, box.items.length, deep.get("a")!.length, show()); }
for (let i = 10; i < 12; i++) { outer(i); console.log(m.size, st.size, xs.length, o.n, o.list.length, box.n, box.items.length, deep.get("a")!.length, show()); }
while (m.size < 6) { arrow(100 + m.size); } console.log(show());
while (xs.length < 8) { arrow(200 + xs.length); } console.log(show());
while (o.n < 10) { arrow(300 + o.n); } console.log(show());
while (st.size < 12) { arrow(400 + st.size); } console.log(show());
do { arrow(500 + box.n); } while (box.n < 14); console.log(show());
while (deep.get("a")!.length < 16) { arrow(600 + xs.length); } console.log(show());
[7, 8].forEach((x) => { outer(x); console.log(m.size, st.has(x), xs[xs.length - 1], o.list[o.list.length - 1]); });
function direct(): void { for (const x of [21, 22]) { m.set("d" + x, x); st.add(x); xs.push(x); o.n = x; deep.set("b" + x, [x]); console.log(m.get("d" + x), st.has(x), xs[xs.length - 1], o.n, deep.size); } }
direct();
const queue: number[] = [1]; const order: number[] = []; const visited = new Set<number>();
function visit(x: number): void { if (visited.has(x) || x > 20) { return; } visited.add(x); order.push(x); queue.push(x * 2); queue.push(x * 3); }
function walk(): void { let i = 0; while (i < queue.length) { visit(queue[i]); i += 1; } }
walk(); console.log(order.join(","), queue.length);
const stack: number[] = [5]; let count = 0; function pop(): void { while (stack.length > 0) { const x = stack.pop()!; count += 1; if (x > 0) { stack.push(x - 1); } } } pop(); console.log(count, stack.length);
const grid = [[0, 0], [0, 0]]; function mark(i: number, j: number): void { grid[i][j] += 1; } for (let i = 0; i < 2; i++) { for (let j = 0; j < 2; j++) { mark(i, j); mark(i, j); console.log(grid[i][j], grid.map((r) => r.join("")).join("|")); } }
const table = [3, 1, 2]; function order2(): void { table.sort((a, b) => a - b); } for (const k of [0]) { order2(); console.log(table[0], table.join("")); }
