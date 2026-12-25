// The methods of Map refuse a Set and those of Set refuse a Map, which is how a program tells them apart.
const names = (c) => Object.getOwnPropertyNames(c.prototype).filter((k) => k !== "constructor").sort(); const s = new Set([1]); const m = new Map([[1, 2]]);
for (const [c, v] of [[Map, s], [Set, m], [Map, {}], [Map, m], [Set, s]]) console.log(c.name, names(c).map((k) => { const d = Object.getOwnPropertyDescriptor(c.prototype, k); try { return k + ":" + typeof (d.get ? d.get.call(v) : d.value.call(v, k === "forEach" ? () => {} : new Set())); } catch (e) { return k + ":" + e.name; } }).join(" "));
const isMap = (x) => { try { Map.prototype.has.call(x); return true; } catch { return false; } }; console.log(isMap(m), isMap(s), isMap([]), m.size, s.size);
