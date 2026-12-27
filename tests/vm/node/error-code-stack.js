const { StringDecoder } = require('string_decoder');

for (const fn of [
  () => new URLSearchParams([['only-one']]),
  () => new StringDecoder('bogus-encoding'),
]) {
  try {
    fn();
  } catch (e) {
    const first = e.stack.split('\n')[0];
    console.log(e.code, first);
  }
}
