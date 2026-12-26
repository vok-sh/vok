// The loops, spreads and patterns of own-iterators.js after enough calls to compile them.
const g = function* () { yield "own"; }; Array.prototype[Symbol.iterator] = g;
class Own extends Array { *[Symbol.iterator]() { yield "sub"; } } class P extends Array {}
function sum(a) { let s = 0; for (const v of a) s += v; const [x] = a; return s + x + [...a].length; } let last; for (let i = 0; i < 3000; i++) last = sum([1, 2, 3]); console.log(last, sum(P.of(1, 2)), sum(new Own(1, 2))); for (let i = 0; i < 3000; i++) last = sum([1, 2, 3]); console.log(last);
const own = [1, 2]; own[Symbol.iterator] = function* () { yield 9; }; console.log(sum(own)); const saved = Array.prototype[Symbol.iterator]; Array.prototype[Symbol.iterator] = function* () { yield 7; }; console.log(sum([1, 2, 3])); Array.prototype[Symbol.iterator] = saved; console.log(sum([1, 2, 3]));
