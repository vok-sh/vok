// A constant string compared with a constant number, which compiled code holds as a bare number.
function f(a) { const n = 65536, m = 1.5, t = true; let s = 0; for (let i = 0; i < 3; i++) { if ("abc" === n) s++; if (n !== "abc") s += 2; if ("k" == m) s += 4; if (m === "k") s += 8; if ("x" === t) s += 16; if (typeof a === n) s += 32; if (n == "65536") s += 64; if (4194304 === "abc" || "abc" === 0) s += 128; } return s; }
let r = 0; for (let i = 0; i < 3000; i++) r = f(i); console.log(r); const got = [65536, 4096, 5, -1, 1e300].map((v) => ["a" === v, v === "a", "a" == v, `${v}` == v]); console.log(JSON.stringify(got));
console.log(["b".indexOf("b") === 65536, "a" === 65536 ? 1 : 2, "a" !== 1048576]);
const bad = (f) => { try { return f(); } catch (e) { return e.name; } }; function g() { return bad(() => (65536)()); } for (let i = 0; i < 300; i++) g(); console.log(g());
