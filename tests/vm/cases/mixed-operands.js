// Each operator over each pair of kinds of value: `true == Symbol()` once recursed without end.
const V = [null, undefined, true, 0, NaN, "", "1", 1n, Symbol.iterator, {}, [1], Object(1n), Object(Symbol.iterator), { [Symbol.toPrimitive]() { return Symbol.iterator; } }, { [Symbol.toPrimitive]() { return {}; } }, Object.create(null)];
const cell = (f, a, b) => { try { const r = f(a, b); return (typeof r)[0] + String(r).slice(0, 6); } catch (e) { return e.name[0] + "!"; } };
for (const op of ["==", "!=", "+", "-", "<", ">=", "&", ">>>", "in"]) {
    const f = new Function("a", "b", `return a ${op} b`);
    for (const a of V) { console.log(op, V.map((b) => cell(f, a, b)).join(" ")); }
}
for (const op of ["+", "-", "~", "!"]) { const f = new Function("a", `return ${op}a`); console.log(op, V.map((a) => cell(f, a)).join(" ")); }
console.log("[]", V.map((k) => cell(() => ({ [k]: 1 }, "ok"))).join(" "));
