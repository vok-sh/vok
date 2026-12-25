// The same where another task changes it while the loop waits.
const pause = (): Promise<void> => new Promise<void>((done) => { setTimeout(() => { done(); }, 1); });
const seen = new Set<number>(); const log: string[] = []; const memo = new Map<number, number>();
async function fill(from: number): Promise<void> { for (const x of [1, 2, 3]) { await pause(); seen.add(from + x); log.push("f" + x); } }
async function watch(): Promise<void> { let turns = 0; while (seen.size < 3 && turns < 1000) { turns += 1; await pause(); } console.log(seen.size >= 3, log.length >= 3); }
function fib(n: number): number { if (memo.has(n)) { return memo.get(n)!; } let r = n; for (const k of [n]) { if (k > 1) { r = fib(k - 1) + fib(k - 2); } memo.set(k, r); } return r; }
async function run(): Promise<void> { await Promise.all([fill(0), watch()]); console.log(seen.size, fib(50), memo.size); }
await run();
