// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A Record is an object: its printed value, its JSON, its spread and the order of its keys.
type Box = { id: number; tags: Record<string, string[]> };
function size(r: Record<string, number>): number { return Object.keys(r).length; }

export function main(): void {
    const r: Record<string, number> = { b: 1, a: 2 }; r["c"] = 3; r["a"] = 5;
    console.log(JSON.stringify(r), JSON.stringify({ r }), Object.keys(r).join(), Object.values(r).join()); console.log(r);
    console.log(Object.keys({ ...r }).join(), Object.values({ ...r, a: 0 }).join(), size({ ...r, j: 2 }), size({}));
    let s = { ...r, z: 9, b: 7 }; console.log(s, JSON.stringify(s)); s["q"] = 1; console.log(size(r), size(s));
    let n: Record<string, number> = {}; console.log(n, JSON.stringify(n)); n["10"] = 1; n["x"] = 3; n["2"] = 2; n["01"] = 5; n["1"] = 4;
    console.log(Object.keys(n).join(), JSON.stringify(n), Object.entries(n).map(([k, v]) => k + v).join()); console.log(n);
    for (const [k, v] of Object.entries({ ...n, "0": 7 })) { console.log(k, v); }
    const byId: Record<number, string> = {}; byId[10] = "a"; byId[2] = "b"; console.log(Object.keys(byId).join(), JSON.stringify(byId)); console.log(byId);
    const box: Box = { id: 1, tags: { k: ["x"], "y-z": [] } }; console.log(JSON.stringify(box)); console.log(box);
    const list: Record<string, { n: number }>[] = [{ a: { n: 1 } }]; console.log(JSON.stringify(list), JSON.stringify({ list }, null, 2)); console.log(list);
    const back = JSON.parse('{"2":1,"1":2,"k":3}') as Record<string, number>; console.log(JSON.stringify(back), Object.keys(back).join(), back["k"]); console.log(back);
    const nest: Record<string, Record<string, number>> = { a: { x: 1 } }; nest["b"] = { y: 2 }; console.log(nest, JSON.stringify(nest));
    const words = ["a", "b", "a"]; const count = words.reduce((acc, w) => ({ ...acc, [w]: (acc[w] ?? 0) + 1 }), {} as Record<string, number>); console.log(count);
    const m = new Map<string, number>([["10", 1], ["2", 2]]); console.log(m, JSON.stringify([...m]), JSON.stringify(new Set([1])));
}
main();
