// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// What a catch holds: an Error for each failure of the platform, of the kind that JavaScript throws.
type Conf = { port: number };
class Bad { code = 3; }

function read(text: string): string { try { JSON.parse(text); return "read"; } catch (e) { if (e instanceof Error) { return `${e.name} ${e.message.length > 0}`; } return "other"; } }
function load(text: string): Conf { try { return JSON.parse(text) as Conf; } catch (e) { return { port: e instanceof SyntaxError ? 1 : 2 }; } }
function above(text: string): number { const v = JSON.parse(text) as { n: number }; if (v.n < 0) { throw new Error("below"); } return v.n; }
function mine(): void { throw new Error("mine"); }
function kind(n: number): number { if (n < 0) { throw new TypeError("sign"); } if (n > 9) { throw new RangeError("size"); } return n; }

export function main(): void {
    console.log("text", read("{}"), read("{bad"), read(""), load('{"port":80}').port, load("x").port);
    for (const text of ['{"n":1}', '{"n":-1}', "{"]) {
        try { console.log("number", above(text)); } catch (e) { console.log("number", e instanceof Error, e instanceof SyntaxError, e instanceof TypeError); }
    }
    for (const n of [1, -1, 10]) {
        try { console.log("kind", kind(n)); } catch (e) { console.log("kind", e instanceof TypeError, e instanceof RangeError, e instanceof Error, String(e), `${e}`); }
    }
    try { try { JSON.parse("{"); } catch (e) { throw e; } } catch (e) { console.log("again", e instanceof SyntaxError); } finally { console.log("end"); }
    try { try { JSON.parse("{"); } catch (e) { throw new Error("load failed"); } } catch (e) { console.log("other", e instanceof SyntaxError, String(e)); }
    try { JSON.parse("[1]"); mine(); } catch (e) { console.log("two kinds", e instanceof Error ? e.message : "?"); }
    try { JSON.parse("{"); } catch (e) { console.log("cast", (e as Error).name); }
    try { throw new Bad(); } catch (e) { console.log("own", e instanceof Error, e instanceof Bad); }
    try { throw "text"; } catch (e) { console.log("text", e instanceof Error, e); }
}
main();
