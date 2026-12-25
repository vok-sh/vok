const T = (n, f) => { try { console.log(n, JSON.stringify(f())); } catch (e) { console.log(n, e.name); } };
const g = (v) => { try { if (v) { return 1; } } finally { console.log(((({ a: z = 5, ...w }) => { const [m, n] = [z, w]; let k = 0; for (const q of [1, 2]) { k += q; } return JSON.stringify([m, n, k]); })({ b: 2 }))); } return 2; };
T("a", () => g(true)); T("b", () => g(false)); T("c", () => { try { throw 1; } finally { console.log((({ x, ...y }, [p, q]) => JSON.stringify([x, y, p, q]))({ x: 1, z: 2 }, [3, 4])); } });
for (const v of [0, 1, 2]) T("d" + v, () => { l: for (;;) { try { if (v === 0) return 7; if (v === 1) break l; if (v === 2) throw new RangeError(); } finally { x; let x = 1; } } return 8; });
for (const v of [0, 1, 2]) T("e" + v, () => { const o = []; for (let i = 0; i < 2; i++) { try { if (v === 0) continue; if (v === 1) return o; } finally { class A { #p = i; q() { return this.#p; } } const f = () => y; const y = i; o.push(new A().q(), f()); } } return o; });
