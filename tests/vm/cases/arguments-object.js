// The arguments object is array-like and no array.
function all() { return arguments; }
const a = all(1, "b", [3]);
console.log(Array.isArray(a), Object.prototype.toString.call(a), a.length, typeof a.push, a instanceof Array, Object.getPrototypeOf(a) === Object.prototype);
console.log(JSON.stringify(a), JSON.stringify({ a: all() }), Object.keys(a).join(), Reflect.ownKeys(a).length, `${a}`, a);
console.log([...a].length, Array.from(a).length, [].concat(a, a).length, [0].concat(...a).join(), [a].flat().length, Array.prototype.slice.call(a, 1).length);
console.log(Math.max.apply(null, all(4, 9, 2)), Math.max(...all(4, 9, 2)), (function () { let n = 0; for (const x of arguments) n += x; return n; })(1, 2, 3));
console.log(Array.prototype.map.call(all(1, 2), (x) => x * 2), Array.prototype.join.call(all(1, 2), "+"), typeof all().callee, all());
(function () { "use strict"; console.log(Object.getOwnPropertyDescriptor(arguments, "length").enumerable, Array.isArray(arguments), arguments); })(7);
for (let i = 0; i < 3000; i++) { if (all(i, i)[1] !== i || Array.isArray(all(i))) { console.log("bad", i); break; } }
