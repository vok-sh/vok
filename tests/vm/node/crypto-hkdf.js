const crypto = require('crypto');

const dk = crypto.hkdfSync('sha256', 'ikm', 'salt', 'info', 32);
console.log('sync', Buffer.from(dk).toString('hex'));

const secret = crypto.createSecretKey(Buffer.from('ikm'));
const dk2 = crypto.hkdfSync('sha256', secret, 'salt', 'info', 32);
console.log('keyobj', Buffer.from(dk2).toString('hex'));

(async () => {
  const { subtle } = crypto.webcrypto;
  const k = await subtle.importKey('raw', Buffer.from('ikm'), 'HKDF', false, ['deriveBits']);
  const bits = await subtle.deriveBits(
    { name: 'HKDF', hash: 'SHA-256', salt: Buffer.from('salt'), info: Buffer.from('info') },
    k,
    256
  );
  console.log('subtle', Buffer.from(bits).toString('hex'));
})();
