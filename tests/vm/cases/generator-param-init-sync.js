const log = [];
function* g([x], y = (log.push("def"), 10)) {
  log.push("body");
  yield x + y;
}
const it = g([5]);
log.push("after-call");
log.push(it.next().value);

const bad = { [Symbol.iterator]() { throw new TypeError("boom"); } };
try { g(bad); log.push("no-throw"); } catch (e) { log.push("gen:" + e.name); }

async function* ag([x]) { yield x; }
try { ag(bad); log.push("no-throw-ag"); } catch (e) { log.push("agen:" + e.name); }

const it2 = g([1]);
log.push("ret:" + it2.return(99).value);
console.log(log.join(","));
