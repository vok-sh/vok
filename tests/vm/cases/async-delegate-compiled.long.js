// Deep yield* in an async generator, often enough that the code is compiled.
async function* deep(n) { if (n === 0) { for (let i = 0; i < 3; i++) yield i; return 1; } return 1 + (yield* deep(n - 1)); }
let sum = 0;
for (let i = 0; i < 2000; i++) { const g = deep(3); let r; while (!(r = await g.next()).done) sum += r.value; sum += r.value; }
console.log("deep", sum);
