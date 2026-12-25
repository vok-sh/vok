// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A Map gives its pairs to a spread and to Array.from, a Set and a list their items.
class Held { by: Map<string, number> = new Map<string, number>([["x", 5], ["y", 4]]); }
export function main(): void {
    const m = new Map<string, number>([["a", 2], ["b", 1]]); const s = new Set<string>(["p", "q"]); const held = new Held();
    console.log(JSON.stringify([...m]), JSON.stringify(Array.from(m)), JSON.stringify([...m.values()]), JSON.stringify([...m.keys()]));
    console.log(JSON.stringify([...m].sort((a, b) => a[1] - b[1])), [...m].map(([k, v]) => `${k}${v}`).join(), JSON.stringify([...s]), JSON.stringify(Array.from(s)));
    const copy = new Map<string, number>([...m, ...held.by]); console.log(copy.size, JSON.stringify([...copy]), JSON.stringify([...held.by]));
    const top = [...m].filter(([, v]) => v > 1); console.log(top.length);
}
main();
