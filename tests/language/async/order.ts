// Calls of async functions in each other, up to four and fifty deep: which statement runs next is what Node does.
let out = "";
function say(s: string): void { out += s + " "; }
function show(name: string): void { console.log(name + ": " + out); out = ""; }
async function wait(ms: number): Promise<void> { await new Promise<void>((r) => setTimeout(r, ms)); }
async function now(k: number): Promise<number> { say(`n${k}`); return k; }
async function late(k: number, ms: number): Promise<number> { say(`(${k}`); await wait(ms); say(`${k})`); return k; }
async function d1(s: string): Promise<void> { say(s + "1"); await now(1); say(s + "1e"); }
async function d2(s: string): Promise<void> { say(s + "2"); await d1(s); say(s + "2e"); }
async function d3(s: string): Promise<void> { say(s + "3"); await d2(s); say(s + "3e"); }
async function d4(s: string): Promise<void> { say(s + "4"); await d3(s); say(s + "4e"); }
async function loop(s: string): Promise<void> { for (let i = 0; i < 3; i++) { say(`${s}${i}`); await now(i); } say(s + "end"); }
async function chain(n: number): Promise<number> { if (n === 0) { say("bottom"); return 0; } const v = await chain(n - 1); return v + 1; }
async function early(k: number): Promise<number> { say("e"); if (k > 0) { throw new Error(`no ${k}`); } return k; }
async function guarded(k: number): Promise<void> { say("g"); try { const v = await early(k); say(`ok${v}`); } catch (e) { say("caught"); } finally { say("fin"); } say("after"); }
class Box { n = 0; async add(k: number): Promise<number> { this.n += k; await now(k); this.n += k; return this.n; } async both(): Promise<number> { const a = await this.add(1); const b = await this.add(2); return a + b; } }
// A counter that a call inside a call changes before the caller reads it.
let count = 0; async function add(): Promise<void> { count += 1; } async function twice(): Promise<void> { await add(); await add(); }
export async function main(): Promise<void> {
    { const p = d1("a"); say("main"); await p; show("depth 1"); }
    { const p = d2("a"); say("main"); await p; show("depth 2"); }
    { const p = d3("a"); say("main"); await p; show("depth 3"); }
    { const p = d4("a"); say("main"); await p; show("depth 4"); }
    { const p = loop("x"); say("main"); await p; show("loop"); }
    { const p = loop("x"); const q = loop("y"); say("main"); await p; await q; show("two loops"); }
    { const ps = [now(1), late(2, 60), now(3), late(4, 1)]; say("main"); const vs = await Promise.all(ps); say(vs.join(",")); show("all"); }
    { const p = now(7); say("main"); const v = await p; say(`v${v}`); show("settled"); }
    { const p = late(8, 3); const q = now(9); say("main"); say(`${await q}`); say(`${await p}`); show("pending and settled"); }
    { setTimeout(() => say("t0"), 0); setTimeout(() => say("t3"), 15); const p = d2("a"); say("main"); await p; await wait(40); show("timers"); }
    { const p = chain(50); say("main"); say(`${await p}`); show("chain"); }
    { const p = guarded(1); say("main"); await p; show("throw first"); }
    { const p = guarded(0); const q = guarded(1); say("main"); await p; await q; show("throw and not"); }
    { const p = early(2); say("main"); try { await p; } catch (e) { say("late catch"); } show("caught later"); }
    { const b = new Box(); const p = b.both(); say(`main${b.n}`); say(`${await p}`); say(`${b.n}`); show("methods"); }
    { const go = async (): Promise<void> => { say("g1"); await now(1); say("g2"); }; const p = go(); const q = go(); say("main"); await q; await p; show("arrow"); }
    { const p = twice(); say(`${count}`); await p; say(`${count}`); show("counter"); }
    { const p = late(1, 2); const a = async (s: string): Promise<void> => { say(s); const v = await p; say(`${s}${v}`); await now(0); say(s + "e"); }; const x = a("x"); const y = a("y"); say("main"); await x; await y; await p; say("over"); show("two wait"); }
    { const p = now(1); say("main"); await p; const q = now(2); await p; say("again"); await q; show("over twice"); }
    { const p = late(1, 2); const q = now(2); say("main"); const vs = await Promise.all([p, q, p]); say(vs.join(",")); await p; show("all twice"); }
}
main();
