// A non-HTTP server that writes immediately on connect while Happy Eyeballs abandons a stalled first attempt:
// close() must close the connecting socket before the server writes to it, so the server sees EOF rather than ECONNRESET.
const net = require('net');
const http = require('http');

const lookup = (name, options, done) => {
  done(null, [{ address: '::1', family: 6 }, { address: '127.0.0.1', family: 4 }]);
  // Keep the main thread busy past autoSelectFamilyAttemptTimeout so the first attempt times out.
  const until = Date.now() + 80;
  while (Date.now() < until) {}
};
const server = net.createServer((socket) => {
  socket.on('end', () => socket.end());
  socket.resume();
  socket.write(Buffer.from('foo\r\n'));
});
server.listen(0, () => {
  const req = http.get({
    port: server.address().port,
    host: 'two.test',
    lookup,
    autoSelectFamily: true,
    autoSelectFamilyAttemptTimeout: 10,
    headers: { Connection: 'Upgrade', Upgrade: 'websocket' }
  });
  req.on('error', (err) => {
    console.log('error', err.code);
    req.destroy();
    req.on('close', () => { console.log('req close'); server.close(() => console.log('server closed')); });
  });
  req.on('close', () => console.log('close event'));
});
