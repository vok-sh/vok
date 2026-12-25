// The text of an array that holds itself, and each element's own toLocaleString.
const a = [1]; a.push(a, 2); console.log(String(a), a.join("-"), `${[a, 3]}`, [[a], a].toString());
const b = [], c = [b, "x"]; b.push(c, "y"); console.log(String(b), String(c), String(b));
const o = { toString() { return "<" + list.join() + ">"; } }; const list = [1, o]; console.log(String(list), list.join(";"));
try { [{ toString() { throw new Error("stop"); } }].join(); } catch (e) { console.log(e.message, String(a)); }
console.log([1234.5, null, [2], undefined, "s"].toLocaleString(), [{ toLocaleString() { return "own"; } }].toLocaleString(), ({ toString() { return "t"; } }).toLocaleString());
class L extends Array { join() { return "joined"; } } console.log(String(L.of(1, 2)), Array.prototype.toString.call({ length: 1 }), Array.prototype.toString.call({ join: () => "mine" }));
