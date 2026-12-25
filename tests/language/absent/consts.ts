// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A test of a module's const narrows it in each function, arrow and arm, as it narrows a local.
type Shape = { kind: "dot" } | { kind: "list"; items: number[] };
type Config = { host: string; port: number };
function build(n: number): Shape { return n > 0 ? { kind: "list", items: [n, n + 1] } : { kind: "dot" }; }
function config(n: number): Config | undefined { return n > 0 ? { host: "h", port: n } : undefined; }
function count(n: number): number | null { return n > 0 ? n : null; }
class Box { n = 0; put(x: number): void { this.n += x; } }
const shape = build(4); const dot = build(0); const cfg = config(80); const none = config(0); const n = count(3); const box: Box | undefined = new Box();
function early(s: string): string { if (shape.kind !== "list") { return s; } return s + shape.items.length; }
function branch(): number { if (shape.kind === "list") { return shape.items[1]; } return 0; }
function cases(): number { switch (shape.kind) { case "list": return shape.items[0]; case "dot": return 0; } }
const arrow = (): number => { if (dot.kind === "list") { return dot.items.length; } return -1; };
function arms(): string { return cfg !== undefined ? cfg.host + cfg.port : "none"; }
function both(): boolean { return shape.kind === "list" && shape.items[0] === 4 && cfg !== undefined && cfg.port === 80; }
function closure(): number[] { if (cfg === undefined || shape.kind !== "list") { return []; } return [1, 2].map((x) => x + cfg.port + shape.items[0]); }
function sum(): number { let all = 0; for (const x of [1, 2]) { if (n === null) { continue; } all += n * x; } return all; }
function gone(): string { if (none) { return none.host; } return "gone"; }
export function main(): void {
    console.log(early("s"), branch(), cases(), arrow(), arms(), both(), closure(), sum(), gone()); box?.put(3); if (box) { box.put(4); console.log(box.n); }
}
main();
