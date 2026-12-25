// Map, Set and Object.fromEntries: what they take, what a class replaces, and what a missing argument is.
const s = new Set([-0]); console.log(Object.is([...s][0], 0), s.has(-0), Object.is([...new Map([[-0, 1]]).keys()][0], 0)); console.log(new Set([1]).add(), new Map().set("k"), new Map().set());
class M extends Map { set(k, v) { return super.set(k, "<" + v + ">"); } } class S extends Set { add(v) { return super.add(v * 2); } } console.log(new M([["a", 1]]).get("a"), [...new S([1, 2])]);
console.log(new Map([{ 0: "a", 1: "b" }, ["c"]]), Object.fromEntries([{ 0: "a", 1: "b" }]), Object.fromEntries(new Map([["x", 1]])));
const log = []; const it = { [Symbol.iterator]() { return { next: () => ({ value: 5, done: false }), return() { log.push("closed"); return {}; } }; } };
for (const f of [() => new Map(it), () => Object.fromEntries(it), () => new M(it), () => Object.fromEntries(["ab"]), () => new Map([1])]) { try { f(); console.log("no error"); } catch (e) { log.push(e.name); } } console.log(log.join());
console.log(Object.groupBy([1, , 3], (x) => typeof x), Map.groupBy([, 1], (x) => x).size, [1, 2, 3].values().drop(Infinity).toArray(), [1, 2].values().take(Infinity).toArray());
function f() { const s = new Set(); s.add(); return s.has(undefined) && s.size === 1; } let n = 0; for (let i = 0; i < 3000; i++) { if (f()) n++; } console.log(n);
