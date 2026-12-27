const log = [];
function* inner() {
  try { yield "a"; yield "b"; } finally { log.push("inner"); }
}
function* outer() {
  try { const r = yield* inner(); yield "got:" + r; } finally { log.push("outer"); }
}
const g = outer();
console.log(g.next().value);
console.log(JSON.stringify(g.return("early")));
console.log(log.join(","));
