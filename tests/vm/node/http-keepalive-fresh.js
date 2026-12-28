// A new HTTP connection accepted after the server has ticked past keepAliveTimeout must not be swept as idle.
const http = require('http');
const net = require('net');

const server = http.createServer((req, res) => res.end('ok'));
server.keepAliveTimeout = 2000;
server.keepAliveTimeoutBuffer = 0;

server.listen(0, '127.0.0.1', () => {
  const port = server.address().port;
  const c1 = net.connect(port, '127.0.0.1', () => {
    c1.write('GET / HTTP/1.1\r\nHost: x\r\n\r\n');
  });
  c1.on('data', () => {
    c1.destroy();
    setTimeout(() => {
      const c2 = net.connect(port, '127.0.0.1', () => {
        setTimeout(() => {
          if (c2.destroyed) { console.log('closed-early'); server.close(); return; }
          c2.write('GET / HTTP/1.1\r\nHost: x\r\n\r\n');
        }, 1100);
      });
      let got = '';
      c2.on('data', (d) => {
        got += d.toString('utf8');
        if (got.endsWith('\r\n\r\nok')) {
          console.log('ok');
          c2.destroy();
          server.close();
        }
      });
      c2.on('end', () => {
        if (!got.endsWith('\r\n\r\nok')) {
          console.log('ended-empty');
          server.close();
        }
      });
      c2.on('error', (e) => {
        console.log('error:' + e.code);
        server.close();
      });
    }, 2200);
  });
});
