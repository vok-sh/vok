// The global WebSocket: undici's handshake leaves HTTP, so it goes through Node's http.request (vm/node/upgrade.vok). A
// connection opens and closes with the server's code; an answer that is no upgrade, a wrong accept key and a server that
// is not there are an error and a close with 1006. A fetch of the same program still goes its own way.
const http = require('http');
const crypto = require('crypto');
const server = http.createServer((request, response) => { response.statusCode = 404; response.end('no'); });
server.on('upgrade', (request, socket) => {
  const key = request.url === '/bad' ? 'x' : request.headers['sec-websocket-key'];
  const accept = crypto.createHash('sha1').update(key + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  if (request.url === '/404') { socket.end('HTTP/1.1 404 Not Found\r\nContent-Length: 2\r\n\r\nno'); return; }
  // The head and the first frame of the new protocol in one write: a close with 1001 and "bye".
  socket.write(Buffer.concat([
    Buffer.from('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ' + accept + '\r\n\r\n'),
    Buffer.from([0x88, 5, 0x03, 0xe9, 0x62, 0x79, 0x65]),
  ]));
  socket.on('data', () => socket.end());
  socket.on('error', () => {});
});
function run(url) {
  return new Promise((resolve) => {
    const seen = [];
    const ws = new WebSocket(url);
    ws.onopen = () => seen.push('open');
    ws.onerror = () => seen.push('error');
    ws.onclose = (event) => { seen.push('close', event.code, event.reason, event.wasClean); resolve(seen.join(' ')); };
  });
}
server.listen(0, '127.0.0.1', async () => {
  const at = '127.0.0.1:' + server.address().port;
  for (const path of ['/', '/404', '/bad']) console.log(path, await run('ws://' + at + path));
  const response = await fetch('http://' + at + '/');
  console.log(response.status, await response.text());
  server.close();
  server.closeAllConnections();
  console.log('gone', await run('ws://127.0.0.1:1/'));
});
