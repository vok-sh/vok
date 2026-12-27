const fs = require('fs');
const os = require('os');
const path = require('path');
const { pathToFileURL } = require('url');

(async () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'vok-esm-re-'));
  const file = path.join(dir, 're.mjs');
  fs.writeFileSync(file, 'export default /^[a-z]+\\d+$/i;\n');
  try {
    const mod = await import(pathToFileURL(file).href);
    console.log(mod.default instanceof RegExp, mod.default.test('abc123'), mod.default.test('123'));
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
})();
