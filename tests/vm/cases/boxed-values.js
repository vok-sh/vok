const o = Object(1n); console.log(typeof o, typeof o.valueOf(), typeof BigInt.prototype.valueOf, o + 1n, o instanceof BigInt, Object.prototype.toString.call(o), String(o)); console.log(o);
const sy = Object(Symbol("q")); console.log(typeof sy, typeof sy.valueOf(), sy.description, sy == sy.valueOf(), Object.prototype.toString.call(sy));
console.log(BigInt.prototype.valueOf.call(2n), (5n).toString(2), (5n).toLocaleString()); try { BigInt.prototype.valueOf.call(1); } catch (e) { console.log(e.name); } try { JSON.stringify(o); } catch (e) { console.log(e.name); }
console.log(Object(1), Object("a"), Object(true), Object(Symbol("q")), [Object(1n)]);
