// A cluster's workers listen on one port and answer its connections: each worker is this program again, with its
// listening handle from the primary. The system gives the port: one made from the process id was in use in CI (2026-12-26).
const cluster = require('cluster');
const http = require('http');

if (cluster.isPrimary) {
  let listening = 0;
  let served = 0;
  const workers = [cluster.fork(), cluster.fork()];
  const ask = (port) => http.get(`http://127.0.0.1:${port}/`, (res) => {
    let body = '';
    res.setEncoding('utf8');
    res.on('data', (c) => { body += c; });
    res.on('end', () => {
      if (body === 'ok') served++;
      if (served === 4) { console.log('served', served); for (const w of workers) w.kill(); }
      else ask(port);
    });
  });
  cluster.on('listening', (worker, address) => { if (++listening === 2) { console.log('listening', listening); ask(address.port); } });
  let gone = 0;
  cluster.on('exit', () => { if (++gone === 2) console.log('workers gone'); });
} else {
  http.createServer((req, res) => res.end('ok')).listen(0, '127.0.0.1');
}
