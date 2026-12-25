// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// A server whose handler does not await a call that fails: the failure is reported, and the server answers on.
import * as Http from "vok/http";
import * as Task from "vok/task";
/** What was saved, told at the end: a save ends before its answer arrives, or after it. */
let saved = "";
async function wait(ms: number): Promise<void> { await new Promise<void>((r) => setTimeout(r, ms)); }
async function save(path: string): Promise<void> { await wait(1); if (path === "/bad") { throw new Error("not saved"); } saved += ` ${path}`; }
const listener = sys.listen("127.0.0.1", 0)!; const port = listener.port();
const server = Task.spawn(() => Http.serve(listener, (request: Http.Request) => { void save(request.path); return Http.text(200, `answer ${request.path}`); }));
for (const path of ["/one", "/bad", "/two"]) { const got = await fetch(`http://127.0.0.1:${port}${path}`); console.log(got.status, await got.text()); await wait(20); }
console.log("saved" + saved);
void Task.cancel(server);
