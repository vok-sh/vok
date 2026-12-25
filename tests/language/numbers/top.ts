// Integers at the top of a file that a later store makes numbers.
const half = 2.5;
let sum = 0; sum += half; console.log(sum);
let set = 0; set = half; console.log(set);
let scaled = 1; scaled *= half; console.log(scaled);
let read = 0; read += Number("2.5"); console.log(read);
let inFunction = 0; function add(): void { inFunction += half; } add(); add(); console.log(inFunction);
let inArrow = 0; const store = () => { inArrow = half; }; store(); console.log(inArrow);
let best = -1; for (const v of [0.5, 1.5]) { if (v > best) { best = v; } } console.log(best);
let chosen = half > 3 ? 0 : 1; chosen = half; console.log(chosen);
let first = 0, second = 1; second = half; first = second; console.log(first, second);
let [left, right] = [0, 0]; left = half; console.log(left, right);
const point = { n: 0 }; point.n += half; console.log(point.n, point);
const state = { hits: 0, rate: 0 }; function record(r: number): void { state.hits++; state.rate = r; } record(0.5); console.log(state.hits, state.rate);
const list = [0, 0]; list[0] = half; list.push(half); console.log(list[0], list[2], list);
const cut = [3, 1, 2]; cut.splice(1, 1, 1.5); cut.unshift(half); console.log(cut);
const table = new Map([["a", 1]]); table.set("a", half); console.log(table.get("a"));
for (let i = 0; i < 1; i += 0.25) { console.log(i); }
// What only counts and indexes, or takes a whole number, stays as it is.
let count = 0; for (const x of [1, 2, 4]) { count += x; } console.log(count, [7, 8][count - 6]);
let floor = 0; floor = Math.floor(7.9); console.log(floor, "abcdefgh"[floor]);
