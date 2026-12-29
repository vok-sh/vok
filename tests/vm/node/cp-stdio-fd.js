const cp = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');

const d = fs.mkdtempSync(path.join(os.tmpdir(), 'vok-cp-fd-'));
const f1 = path.join(d, 'sync.txt');
const fd1 = fs.openSync(f1, 'w');
const r = cp.spawnSync('/bin/echo', ['sync-to-fd'], { stdio: ['ignore', fd1, 'ignore'] });
fs.closeSync(fd1);
console.log('sync', r.status, fs.readFileSync(f1, 'utf8').trim());

const bad = cp.spawnSync('/bin/true', [], { stdio: ['ignore', 99999, 'ignore'] });
console.log('badfd', bad.error && bad.error.code, bad.status);

const f2 = path.join(d, 'async.txt');
const fd2 = fs.openSync(f2, 'w');
const child = cp.spawn('/bin/echo', ['async-to-fd'], { stdio: ['ignore', fd2, 'ignore'] });
child.on('close', (code) => {
  fs.closeSync(fd2);
  console.log('async', code, fs.readFileSync(f2, 'utf8').trim());
  fs.rmSync(d, { recursive: true, force: true });
});
