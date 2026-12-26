// An I/O poll turn delivers every completion ready together (accept and connect) before timers run:
// even if the server's connection callback stalls past autoSelectFamilyAttemptTimeout, the client's
// connect completes in the same turn, cancels the timeout, and the server never sees ECONNRESET.
const net = require('net');
const server = net.createServer((socket) => {
  socket.end('hi');
  const until = Date.now() + 30;
  while (Date.now() < until) {}
});
server.listen(0, () => {
  const client = net.connect({
    port: server.address().port,
    host: 'two.test',
    lookup: (name, options, done) => setImmediate(() => {
      done(null, [{ address: '::1', family: 6 }, { address: '127.0.0.1', family: 4 }]);
    }),
    autoSelectFamily: true,
    autoSelectFamilyAttemptTimeout: 10,
  });
  client.on('data', (d) => {
    console.log('data', String(d));
    client.destroy();
    server.close(() => console.log('closed'));
  });
});
