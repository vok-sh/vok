// Timers scheduled after synchronous work or module load must measure delay from now, not from boot.
const start = Date.now();
while (Date.now() - start < 40) {}
const log = [];
const i1 = setImmediate((v) => log.push('imm:' + v), 42);
const i2 = setImmediate(() => log.push('cleared'));
clearImmediate(i2);
process.nextTick(() => log.push('tick'));
setTimeout(() => console.log(log.join(',')), 50);
