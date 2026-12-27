const zlib = require('zlib');

try {
  zlib.gunzipSync(Buffer.from('not gzip'));
} catch (e) {
  console.log(e.code, e.message);
}
