const http = require('http');

const s = http.createServer((req, res) => {
  res.writeHead(200, { 'Content-Type': 'text/plain', 'Trailer': 'X-Checksum, X-Note' });
  res.write('body-data');
  res.addTrailers({ 'X-Checksum': 'abc123', 'X-Note': 'done' });
  res.end();
});

s.listen(0, '127.0.0.1', () => {
  http.get(`http://127.0.0.1:${s.address().port}/`, (res) => {
    let b = '';
    res.on('data', (c) => { b += c; });
    res.on('end', () => {
      console.log(b, res.trailers['x-checksum'], res.trailers['x-note'], JSON.stringify(res.rawTrailers));
      s.close();
    });
  });
});
