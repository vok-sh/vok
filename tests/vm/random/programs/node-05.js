// Node stream module: Readable, Writable, Transform, PassThrough, pipe, objectMode.
const { Readable, Writable, Transform, PassThrough, pipeline } = require("node:stream");

function runByteStream() {
  return new Promise((resolve, reject) => {
    const src = Readable.from(["hello ", "streaming ", "world!"]);
    const upper = new Transform({
      transform(chunk, _enc, cb) {
        cb(null, chunk.toString("utf8").toUpperCase());
      },
    });
    const pt = new PassThrough();
    const chunks = [];
    const sink = new Writable({
      write(chunk, _enc, cb) {
        chunks.push(chunk.toString("utf8"));
        cb();
      },
    });

    pipeline(src, upper, pt, sink, (err) => {
      if (err) reject(err);
      else resolve(chunks.join(""));
    });
  });
}

function runObjectStream() {
  return new Promise((resolve, reject) => {
    const nums = Readable.from([1, 2, 3, 4, 5, 6], { objectMode: true });
    const filterDouble = new Transform({
      objectMode: true,
      transform(n, _enc, cb) {
        if (n % 2 === 0) this.push(n * 10);
        cb();
      },
      flush(cb) {
        this.push(999);
        cb();
      },
    });
    const out = [];
    const sink = new Writable({
      objectMode: true,
      write(val, _enc, cb) {
        out.push(val);
        cb();
      },
    });

    nums.pipe(filterDouble).pipe(sink);
    sink.on("finish", () => resolve(out));
    sink.on("error", reject);
  });
}

function runCustomReadable() {
  return new Promise((resolve) => {
    let i = 0;
    const r = new Readable({
      read() {
        if (i < 4) this.push("chunk-" + i++ + ";");
        else this.push(null);
      },
    });
    let acc = "";
    r.on("data", (c) => { acc += c.toString("utf8"); });
    r.on("end", () => resolve(acc));
  });
}

async function main() {
  console.log("bytes:", await runByteStream());
  console.log("objects:", (await runObjectStream()).join(","));
  console.log("custom:", await runCustomReadable());
}

main();
