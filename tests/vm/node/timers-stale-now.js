// Timers scheduled after synchronous work or module load must measure delay from now, not from boot.
const start = Date.now();
while (Date.now() - start < 40) {}
const scheduled = Date.now();
const log = [];
let waited = false;
let immediate = false;
function finish() {
  if (waited && immediate) console.log(log.join(','));
}
const i1 = setImmediate((v) => {
  log.push('imm:' + v);
  immediate = true;
  finish();
}, 42);
const i2 = setImmediate(() => log.push('cleared'));
clearImmediate(i2);
process.nextTick(() => log.push('tick'));
setTimeout(() => {
  const elapsed = Date.now() - scheduled;
  if (elapsed < 45) log.push('early:' + elapsed);
  waited = true;
  finish();
}, 50);
