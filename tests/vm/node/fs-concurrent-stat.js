const fs = require('fs');
const fsp = require('fs/promises');
const os = require('os');
const path = require('path');

(async () => {
  const dir = await fsp.mkdtemp(path.join(os.tmpdir(), 'vok-stat-'));
  await fsp.mkdir(path.join(dir, 'a/b'), { recursive: true });
  await fsp.writeFile(path.join(dir, 'a/1.txt'), 'one');
  await fsp.writeFile(path.join(dir, 'a/2.txt'), 'two');

  const results = await new Promise((resolve, reject) => {
    const out = {};
    let left = 2;
    const done = (k, s) => {
      out[k] = `${s.isFile()}:${s.isDirectory()}`;
      if (--left === 0) resolve(out);
    };
    fs.lstat(path.join(dir, 'a/1.txt'), (e, s) => (e ? reject(e) : done('file', s)));
    fs.lstat(path.join(dir, 'a/b'), (e, s) => (e ? reject(e) : done('dir', s)));
  });
  console.log('concurrent', results.file, results.dir);

  await fsp.rm(dir, { recursive: true, force: true });
  console.log('exists', fs.existsSync(dir));
})();
