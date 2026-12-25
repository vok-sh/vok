// A Map or Set that its own walk changes: an entry added is met, an entry removed is not, whatever table holds them.
// Rounds of random changes in each kind of walk; each line is a hash of the order that the walk had.
const hash = (text) => { let h = 7; for (let i = 0; i < text.length; i++) h = (h * 31 + text.charCodeAt(i)) % 1000000007; return h; };
let seed = 7; const rnd = n => { seed = (seed * 1103515245 + 12345) % 2147483648; return Math.floor(seed / 65536) % n; };
let total = "";
for (let round = 0; round < 400; round++) {
    const map = new Map(); const set = new Set(); for (let i = 0; i < rnd(20); i++) { map.set(i, i); set.add(i); }
    const change = (k) => {
        for (let j = rnd(4); j > 0; j--) {
            const key = rnd(3) === 0 ? k : rnd(40); const act = rnd(40);
            if (act === 0) { map.clear(); set.clear(); } else if (act < 20) { map.delete(key); set.delete(key); }
            else if (n < 200) { map.set(key, n); set.add(key); }
        }
    };
    let n = 0; const out = []; const way = round % 6; const held = map.keys(); held.next();
    if (way === 0) { for (const x of set) { n++; out.push(x); change(x); if (n > 400) break; } }
    if (way === 1) { for (const [k, v] of map) { n++; out.push(k, v); change(k); if (n > 400) break; } }
    if (way === 2) { map.forEach((v, k) => { n++; out.push(k, v); if (n < 400) change(k); }); }
    if (way === 3) { set.forEach((v, k) => { n++; out.push(k, v); if (n < 400) change(k); }); }
    if (way === 4) { for (const [k, v] of set.entries()) { n++; out.push(k, v); change(k); if (n > 400) break; } }
    if (way === 5) { for (const v of map.values()) { n++; out.push(v); change(v); if (n > 400) break; } }
    const later = held.next(); out.push("|", later.value, later.done, ...map.keys(), "|", ...set);
    if (round % 40 < 6) console.log(way, n, hash(out.join())); total = hash(total + out.join());
}
console.log(total);
const s = new Set([1]); const it = s.values(); it.next(); it.next(); s.add(2); console.log(it.next(), s.size);
const todo = new Set([1]); let met = 0; for (const x of todo) { todo.delete(x); met++; if (x < 100000) todo.add(x + 1); }
console.log(met, todo.size);
const emptied = new Map([[1, 1], [2, 2]]); for (const [k] of emptied) { console.log(k); if (k === 1) { emptied.clear(); emptied.set(3, 3); } }
