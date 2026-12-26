// A Promise that is stored is awaited more than once: by one task, by many at once, after it is over, twice in one Promise.all, and where it was rejected.
function later<T>(v: T, ms: number): Promise<T> { return new Promise<T>((r) => { setTimeout(() => r(v), ms); }); }
async function num(n: number): Promise<number> { await later(0, 1); return n; }
async function bad(): Promise<number> { await later(0, 1); throw new Error("no"); }
let cached: Promise<string> | null = null; let reads = 0;
async function read(): Promise<string> { reads += 1; await later(0, 2); return "cfg"; }
function config(): Promise<string> { if (cached === null) { cached = read(); } return cached; }
class Store { held: Promise<number> | null = null; get(): Promise<number> { if (!this.held) { this.held = num(8); } return this.held; } }
async function use(n: number): Promise<string> { const c = await config(); return `${n}:${c}`; }
export async function main(): Promise<void> {
    const p = num(3); console.log(await p); console.log(await p);
    const q = num(4); console.log(await Promise.all([q, q, num(5), q]), await q);
    console.log(await Promise.all([use(1), use(2), use(3)]), reads); console.log(await config(), reads);
    const b = bad(); for (const i of [1, 2]) { try { await b; } catch (e) { console.log(i, (e as Error).message); } }
    const s = new Store(); console.log(await s.get(), await s.get(), await Promise.all([s.get(), s.get()]));
    const kept = [num(1), num(2)]; console.log(await Promise.all(kept), await Promise.all(kept), await kept[1]);
    const one = later("x", 1); const two = one; await later(0, 5); console.log(await two, await one);
    const m = new Map<string, Promise<number>>(); m.set("a", num(6)); console.log(await m.get("a")!, await m.get("a")!);
    const f = bad(); try { await Promise.all([f, f]); } catch (e) { console.log("all", (e as Error).message); } try { await f; } catch (e) { console.log("again", (e as Error).message); }
    const o = { p: num(9) }; console.log(await o.p, await o.p);
}
main();
