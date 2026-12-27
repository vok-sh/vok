// A computed key in a function that names no constant: the key is in a register, and the function has no table of constants.
function alone(w) { return { [w]: w }; }
function spread(a, w) { return { ...a, [w]: 1 }; }
function before(a, w) { return { [w]: 1, ...a }; }
function getter(w, v) { return { get [w]() { return v; } }; }
function setter(w, out) { return { set [w](v) { out.push(v); } }; }
function method(w) { return { [w]() { return this; } }; }
function nested(a, b) { return { [a]: { [b]: { [a]: b } } }; }
const arrow = (w) => ({ [w]: w });
function* generated(w) { yield { [w]: w }; }
async function later(w) { return { [w]: await w }; }
class Made { static of(w) { return { [w]: w }; } }
function fields(w) { return class { [w] = w; static [w] = w; }; }

console.log(alone("a"), alone(1), alone(Symbol.iterator), spread({}, "a"), spread({ n: 1 }, "n"), before({ n: 2 }, "n"));
console.log(getter("g", 4).g, method("m").m() !== undefined, nested("x", "y"), arrow("b"), [...generated("c")], Made.of("d"));
const out = []; setter("s", out).s = 5; console.log(out, new (fields("e"))().e, fields("e").e);
later("f").then((made) => console.log(made));
try { alone({ toString() { throw new Error("no key"); } }); } catch (e) { console.log(e.message); }
// computed-keys-compiled.long.js runs the 20000-iteration compiled loop.
let sum = 0;
for (let i = 0; i < 200; i++) { sum += spread({ n: i }, "k" + i % 3)["k" + i % 3] + alone(i % 7)[i % 7]; }
console.log(sum);
