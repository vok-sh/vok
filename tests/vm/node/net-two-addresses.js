// A name with two addresses, where the first attempt passes its time: the client goes on with the second one, and the
// connection of the first is closed, so the server ends too (it waited forever for the peer of that connection).
const net = require('net');

const lookup = (name, options, done) => {
  done(null, [{ address: '::1', family: 6 }, { address: '127.0.0.1', family: 4 }]);
  // The attempt has started; its time passes before the loop can see that it connected.
  const until = Date.now() + 60;
  while (Date.now() < until) {}
};
const server = net.createServer((socket) => {
  socket.on('error', () => {});
  socket.on('data', (data) => socket.end(`got ${data}`));
  socket.on('end', () => socket.end());
});
server.listen(0, () => {
  const options = { port: server.address().port, host: 'two.test', lookup, autoSelectFamily: true, autoSelectFamilyAttemptTimeout: 10 };
  const client = net.connect(options, () => {
    console.log('attempts', client.autoSelectFamilyAttemptedAddresses.length);
    client.write('hello');
  });
  client.on('data', (data) => console.log(String(data)));
  client.on('close', () => server.close(() => console.log('closed')));
});
