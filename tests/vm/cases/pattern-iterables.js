const T = (n, f) => { try { console.log(n, JSON.stringify(f())); } catch (e) { console.log(n, e.name); } };
const S = () => new Set([1, 2, 3, 4]);
T(1, () => { const [z, , ...w] = S(); return [z, w]; }); T(2, () => { const [z, y] = S(); return [z, y]; }); T(3, () => { const [, z] = S(); return z; }); T(4, () => (([z, , ...w]) => [w, z])(S())); T(5, () => (([z, y]) => [y, z])(S())); T(6, () => { const [z] = S(); return z; });
T(7, () => { let a, b; [a, b] = S(); return [a, b]; }); T(8, () => { const [z] = "xy"; return z; }); T(9, () => { const [z, ...r] = function* () { yield 1; yield 2; yield 3; }(); return [z, r]; }); T(10, () => { const [[z]] = new Map([[1, 2]]); return z; }); T(11, () => { const [z] = {}; return z; });
T(12, () => { const log = []; const it = { [Symbol.iterator]() { return { next() { log.push("n"); return { done: false, value: 1 }; }, return() { log.push("r"); return {}; } }; } }; const [a, b] = it; return [a, b, log]; });
T(13, () => { const [a = 5, b = a] = [undefined]; return [a, b]; }); T(14, () => { const a = [1, , 3]; const [x, y = 9, ...r] = a; return [x, y, r]; }); T(15, () => (([z, ...w]) => [w, z])(new Set([1, 2])));
