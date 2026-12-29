const os = require('os');

const def = os.userInfo();
const buf = os.userInfo({ encoding: 'buffer' });
const unk = os.userInfo({ encoding: 'bogus' });

console.log(
  typeof def.username === 'string',
  Buffer.isBuffer(buf.username),
  typeof unk.username === 'string',
  unk.username === def.username,
  buf.username.toString('utf8') === def.username
);

const hexInfo = os.userInfo({ encoding: 'hex' });
const b64Info = os.userInfo({ encoding: 'base64' });
console.log('hex', hexInfo.username === Buffer.from(def.username).toString('hex'), hexInfo.homedir === Buffer.from(def.homedir).toString('hex'));
console.log('base64', b64Info.username === Buffer.from(def.username).toString('base64'));
