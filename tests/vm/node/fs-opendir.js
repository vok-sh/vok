const fsp = require('fs/promises');
const os = require('os');
const path = require('path');

(async () => {
  const dir = await fsp.mkdtemp(path.join(os.tmpdir(), 'vok-opendir-'));
  try {
    await fsp.writeFile(path.join(dir, 'x.txt'), 'hi');
    await fsp.mkdir(path.join(dir, 'sub'));
    const d = await fsp.opendir(dir);
    const items = [];
    for await (const e of d) {
      items.push(e.name + (e.isDirectory() ? '/' : ''));
    }
    items.sort();
    console.log(items.join(','));
  } finally {
    await fsp.unlink(path.join(dir, 'x.txt'));
    await fsp.rmdir(path.join(dir, 'sub'));
    await fsp.rmdir(dir);
  }
})();
