const cp = require('child_process');

const r = cp.spawnSync('/no/such/binary/xyz');
console.log('spawnsync-enoent', r.error && r.error.code);

const c = cp.spawn('/no/such/binary/xyz');
c.on('error', (e) => console.log('spawn-enoent', e.code));

const ac = new AbortController();
ac.abort();
const c2 = cp.spawn('sleep', ['5'], { signal: ac.signal });
c2.on('error', (e) => console.log('spawn-abort', e.name, e.code));
