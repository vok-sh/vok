// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A server that keeps a Promise per key in a cache: concurrent requests while it is pending and later requests after it
// settles all receive the same value or the same failure, and the loader runs once per key.
import * as Http from "vok/http";
import * as Task from "vok/task";

let okLoads = 0;
let badLoads = 0;

function wait(ms: number): Promise<void> { return new Promise<void>((r) => setTimeout(r, ms)); }
async function load(key: string): Promise<string> {
    if (key === "/fail") {
        badLoads += 1;
        await wait(15);
        throw new Error(`failed:${key}#${badLoads}`);
    }
    okLoads += 1;
    await wait(15);
    return `${key}#${okLoads}`;
}
const cache = new Map<string, Task.Promise<string, Error>>();
function cached(key: string): Task.Promise<string, Error> {
    const existing = cache.get(key);
    if (existing !== undefined) { return existing; }
    const made = load(key);
    cache.set(key, made);
    return made;
}
async function reply(request: Http.Request): Promise<Http.Response> {
    try {
        const value = await cached(request.path);
        return Http.text(200, value);
    } catch (e) {
        return Http.text(500, (e as Error).message);
    }
}

const listener = sys.listen("127.0.0.1", 0)!;
const port = listener.port();
const server = Task.spawn(() => Http.serve(listener, (request: Http.Request) => await reply(request)));

async function ask(path: string): Promise<string> {
    const res = await fetch(`http://127.0.0.1:${port}${path}`);
    return `${res.status} ${await res.text()}`;
}

const burstOk = await Promise.all([ask("/cfg"), ask("/cfg"), ask("/cfg")]);
const afterOk = await ask("/cfg");
const burstBad = await Promise.all([ask("/fail"), ask("/fail")]);
const afterBad = await ask("/fail");
console.log(burstOk.join("|"), afterOk, okLoads);
console.log(burstBad.join("|"), afterBad, badLoads);
void Task.cancel(server);
