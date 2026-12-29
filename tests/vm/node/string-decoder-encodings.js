const { StringDecoder } = require('string_decoder');

// base64 split across 1-byte chunks
const b64 = new StringDecoder('base64');
let s1 = '';
for (const b of Buffer.from('hello!')) s1 += b64.write(Buffer.from([b]));
s1 += b64.end();
console.log('base64', s1);

// base64url split
const b64u = new StringDecoder('base64url');
console.log('base64url', b64u.write(Buffer.from([0xfb, 0xff])) + b64u.end(Buffer.from([0xfe])));

// utf16le split including surrogate pair
const u16 = new StringDecoder('utf16le');
const src = Buffer.from('A😀Z', 'utf16le');
let s2 = '';
for (let i = 0; i < src.length; i++) s2 += u16.write(src.subarray(i, i + 1));
s2 += u16.end();
console.log('utf16le', s2, s2 === 'A😀Z');

// hex
const hex = new StringDecoder('hex');
console.log('hex', hex.write(Buffer.from([0xde, 0xad])) + hex.end(Buffer.from([0xbe, 0xef])));

const u16odd = new StringDecoder('utf16le');
console.log('u16odd:', JSON.stringify(u16odd.write(Buffer.from([0x3D, 0xD8, 0x41]))), JSON.stringify(u16odd.end()));
