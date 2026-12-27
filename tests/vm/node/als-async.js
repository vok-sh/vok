const { AsyncLocalStorage } = require('async_hooks');
const fs = require('fs');

const als = new AsyncLocalStorage();

async function runReq(id) {
  await Promise.resolve();
  const a = als.getStore();
  await new Promise((r) => setTimeout(r, 5));
  const b = als.getStore();
  return `${id}:${a}:${b}`;
}

Promise.all([
  als.run('req-1', () => runReq('A')),
  als.run('req-2', () => runReq('B')),
]).then((res) => {
  console.log('promises', res.join(','));
  als.run('trace-42', () => {
    fs.stat(__filename, (err, st) => {
      console.log('fs', !err, st.isFile(), als.getStore());
    });
  });
});
