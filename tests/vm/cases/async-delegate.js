// yield* in an async generator: each result of the inner iterator is awaited, and next, throw and return reach it.
const show = (name, r) => console.log(name, JSON.stringify(r));
async function* inner(...values) {
    try { for (const v of values) { const sent = yield v; if (sent !== undefined) console.log("inner got", sent); } return "end"; }
    catch (e) { console.log("inner caught", String(e)); yield "after throw"; return "recovered"; }
    finally { console.log("inner finally"); }
}
async function* outer(...parts) {
    for (const p of parts) { const r = yield* p; console.log("result", r); }
    return "outer end";
}
async function drain(name, g) { const out = []; for await (const v of g) out.push(v); show(name, out); }

await drain("two", outer(inner(1, 2), inner(3)));
await drain("empty", outer(inner(), inner(), inner("x")));
await drain("array of promises", outer([Promise.resolve(1), 2], "ab"));

{
    const g = outer(inner(1, 2, 3));
    show("sent", [await g.next("lost"), await g.next("a"), await g.next("b"), await g.next("c"), await g.next()]);
}
{
    const g = outer(inner(1, 2));
    show("first", await g.next());
    show("throw", await g.throw(new Error("t")));
    show("rest", [await g.next(), await g.next()]);
}
{
    const g = outer(inner(1, 2));
    show("first", await g.next());
    show("return", await g.return(Promise.resolve("r")));
    show("rest", await g.next());
}
{
    // Requests that are queued at once are answered in order.
    const g = outer(inner(1, 2), [3]);
    show("queued", await Promise.all([g.next(), g.next(), g.next(), g.next(), g.next()]));
}
const plain = (steps, more = {}) => ({ [Symbol.asyncIterator]() { return this; }, next() { return steps.shift(); }, ...more });
const tried = async (name, f) => { try { show(name, await f()); } catch (e) { console.log(name, "threw", e.name, e.message); } };
{
    let reads = 0;
    const it = { [Symbol.asyncIterator]() { return this; }, n: 0, get next() { reads++; return async function () { return { value: this.n++, done: this.n > 3 }; }; } };
    await drain("next read once", outer(it));
    console.log(reads);
}
{
    const g = outer(plain([{ value: Promise.resolve(5), done: false }, { value: 6, done: true }]));
    const r = await g.next();
    console.log("a promise as a value is passed on", r.value instanceof Promise, r.done);
    show("end", await g.next());
}
await tried("not an object", () => outer(plain([5])).next());
await tried("rejected", () => outer(plain([Promise.reject(new Error("no"))])).next());
try { await outer(5).next(); } catch (e) { console.log("not iterable", e.name); }
await tried("no throw method", async () => {
    const g = outer(plain([{ value: 1, done: false }], { async return() { console.log("closed", arguments.length); return {}; } }));
    await g.next(); return g.throw(new Error("lost"));
});
await tried("no return method", async () => { const g = outer(plain([{ value: 1, done: false }])); await g.next(); return g.return(9); });
await tried("return says not done", async () => {
    const g = outer(plain([{ value: 1, done: false }, { value: 2, done: true }], { return(v) { return { value: ["kept", v], done: false }; } }));
    await g.next(); const r = await g.return(9); return [r, await g.next()];
});
{
    async function* catches() { try { yield* plain([{ value: 1, done: false }, Promise.reject(new Error("later"))]); } catch (e) { yield `caught ${e.message}`; } finally { yield "finally"; } }
    await drain("caught outside", catches());
}
{
    // Deep delegation (async-delegate-compiled.long.js runs the 2000-iteration compiled loop).
    async function* deep(n) { if (n === 0) { for (let i = 0; i < 3; i++) yield i; return 1; } return 1 + (yield* deep(n - 1)); }
    let sum = 0;
    for (let i = 0; i < 20; i++) { const g = deep(3); let r; while (!(r = await g.next()).done) sum += r.value; sum += r.value; }
    console.log("deep", sum);
}
