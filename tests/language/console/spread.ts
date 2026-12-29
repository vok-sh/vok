// A spread with a field that the record lacks, or with another record, has the fields of all, in the order that JavaScript gives them.
type Cfg = { host: string; port?: number; note: string | null };
type Row = { id: number; tags: string[] };
function defaults(): { a: number } { return { a: 1 }; }
function wide(r: Row) { return { ...r, count: r.tags.length }; }
function main(): void {
    const base = { a: 1, b: 2 }; const other = { b: 5, d: "x" }; const cfg: Cfg = { host: "h", note: null };
    const rows: Row[] = [{ id: 1, tags: ["q"] }, { id: 2, tags: [] }];
    console.log({ ...base, c: 3 }, { c: 3, ...base }, { ...base, a: 9, c: 3 });
    console.log({ ...base, ...other }, { ...other, ...base, e: true }, { ...defaults(), z: 2 }, { ...defaults(), ...other });
    const tls = { ...cfg, tls: true }; console.log(tls.host, tls.tls, tls.port ?? 80, tls.note === null, { ...cfg, x: 1 });
    const rec: Record<string, number> = { x: 1 }; const rec2 = { ...rec, y: 2 }; console.log(rec2["x"], rec2["y"]);
    console.log(rows.map((r) => ({ ...r, count: r.tags.length })), wide(rows[0]).count);
    let nested = { ...base, n: { ...other, k: 1 } }; nested.n.k = 7; console.log(nested);
    const { a, ...rest } = { ...base, c: 3 }; console.log(a, rest);
    let t = { ...base, c: 3 }; t.c = 1.5; t = { ...t, a: 0.5 }; console.log(t);
    let i = 0; const next = (): number => { i += 1; return i; }; console.log({ k: next(), ...base, c: next() }, i);
}
main();
