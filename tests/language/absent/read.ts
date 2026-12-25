// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// JSON.parse of a field `x?: T | null` tells a null from a field that the text lacks, and JSON.stringify writes it again.
type In = { t?: string | null; v: number | null };
type Q = { k: number; list?: number[] | null; m?: Partial<{ a: number | null }>; name?: string | null; r?: In | null };
function say(q: Q): void { console.log(q.name === null, q.name === undefined, q.list === null, q.list === undefined, q.r === null, q.r === undefined, JSON.stringify(q)); }
export function main(): void {
    const texts = ['{"k":1}', '{"k":1,"list":null,"name":null,"r":null}', '{"k":2,"list":[],"m":{"a":null},"name":"","r":{"t":null,"v":null}}', '{"k":2,"list":[1,2],"m":{},"r":{"v":1}}'];
    for (const text of texts) { const q: Q = JSON.parse(text); say(q); }
    const old: Q = { k: 1, list: [1], name: "x" }; const change = JSON.parse('{"k":2,"name":null}') as Q; say({ ...old, ...change });
    const all: Q[] = JSON.parse('[{"k":1,"name":null},{"k":2}]'); console.log(JSON.stringify(all), all.map(q => q.name === null).join());
    const by: Record<string, Q> = JSON.parse('{"a":{"k":1,"name":null},"b":{"k":2}}'); console.log(JSON.stringify(by));
}
main();
