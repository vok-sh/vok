// A finally block, and the close of a loop's iterator, run once on each way out, also when they throw.
let n = 0, log = [];
function f() { try { return 1 } finally { n++; throw 2 } }
try { f() } catch (e) { console.log(e, n) }
function g() { try { return 1 } catch (e) { log.push("c" + e); return 5 } finally { log.push("f"); throw 7 } }
try { console.log(g()) } catch (e) { console.log(e, log) }
function h() { for (const x of { [Symbol.iterator]() { return { next: () => ({ value: 1, done: false }), return() { n += 10; throw 9 } } } }) { return 3 } }
n = 0; try { h() } catch (e) { console.log(e, n) }
function k() { for (const x of { [Symbol.iterator]() { return { next: () => ({ value: 1, done: false }), return() { n += 10; throw 9 } } } }) { break } return 4 }
n = 0; try { k() } catch (e) { console.log(e, n) }
function o() { try { try { return 1 } finally { throw 2 } } catch (e) { return "o" + e } }
console.log(o());
function p() { try { try { return 1 } finally { log.push("i") } } finally { log.push("o"); throw 3 } }
log = []; try { p() } catch (e) { console.log(e, log) }
function q() { for (let i = 0; i < 2; i++) { try { continue } finally { n++; if (i) throw 6 } } }
n = 0; try { q() } catch (e) { console.log(e, n) }
function* gen() { try { yield 1; yield 2 } finally { log.push("gf"); yield 3 } }
log = []; for (const v of gen()) { log.push(v); break } console.log(log);
{ const it = gen(); console.log(it.next(), it.return(8), it.next(), it.next()) }
function r2() { try { throw 1 } catch (e) { return "c" + e } finally { return "f" } }
function r3() { a: for (;;) { try { return 1 } finally { break a } } return "past" }
function r4() { for (const i of [0, 1]) { try { if (i) return i; continue } catch (e) { log.push(e) } finally { log.push("f" + i) } } }
log = []; console.log(r2(), r3(), r4(), log);
async function as() { for await (const x of (async function* () { try { yield 1 } finally { log.push("af") } })()) { try { return x } finally { await null; log.push("in") } } }
async function at() { try { return await 1 } finally { await null; n++; throw 4 } }
(async () => { log = []; n = 0; console.log(await as(), log); try { await at() } catch (e) { console.log(e, n) } })();
