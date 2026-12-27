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
