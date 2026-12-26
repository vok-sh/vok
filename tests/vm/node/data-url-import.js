// Dynamic import() of data: URLs (ESM), matching Node 24.
(async () => {
    const m1 = await import("data:text/javascript,");
    const m2 = await import("data:text/javascript,export const a = 42;");
    const m3 = await import("data:text/javascript;base64,ZXhwb3J0IGNvbnN0IGIgPSAxMjM7");
    const m4 = await import("data:text/javascript;charset=utf-8,export%20const%20c%20%3D%20%22hi%22%3B");
    const m5 = await import("data:text/javascript,export const d = 1;#frag");
    const m6 = await import("data:text/javascript,import p from 'node:path'; export const joined = p.join('x', 'y'); export const meta = { url: import.meta.url, hasDir: 'dirname' in import.meta, hasFile: 'filename' in import.meta };");
    const m1b = await import("  DATA:text/javascript,");
    const mFragA = await import("data:text/javascript,export const v = 1;#a");
    const mFragB = await import("data:text/javascript,export const v = 1;#b");
    const mApp = await import("DATA:application/javascript,export const x = 1;//\nexport const y = 2;");
    const mJsonSuffix = await import("data:text/javascript,export const j = 7;//a.json");
    const mNodeSuffix = await import("data:text/javascript,export const n = 8;//a.node");
    let badTs = "";
    try { await import("data:text/javascript,import { nonexistent } from 'node:path'; export const x = 1;//a.ts"); } catch (e) { badTs = e.name; }
    let badMime = "";
    try { await import("data:text/plain,hello"); } catch (e) { badMime = `${e.name}:${e.code}`; }
    let badB64 = "";
    try { await import("data:text/javascript;base64,AA="); } catch (e) { badB64 = `${e.name}:${e.code}`; }
    let badRel = "";
    try { await import("data:text/javascript,import './data-url-import.js';"); } catch (e) { badRel = `${e.name}:${e.code}`; }
    let badReq = "";
    try { require("data:text/javascript,"); } catch (e) { badReq = e.code; }
    let badUtf8 = "";
    try { await import("./afé.js"); } catch (e) { badUtf8 = e.name; }
    console.log(
        Object.keys(m1).length, m2.a, m3.b, m4.c, m5.d,
        m6.joined, m6.meta.url.startsWith("data:"), m6.meta.hasDir, m6.meta.hasFile,
        m1 === m1b, mFragA !== mFragB,
        mApp.x, mApp.y, mJsonSuffix.j, mNodeSuffix.n,
        badTs, badMime, badB64, badRel, badReq, badUtf8
    );
})();
