// fetch with a body, to a server of the same process.
const { createServer } = require("node:http");
const server = createServer((req, res) => {
    let body = "";
    req.on("data", (c) => (body += c));
    req.on("end", () => { res.writeHead(201, { "content-type": "text/plain" }); res.end(`${req.method} ${body.length} ${body.slice(0, 20)}`); });
});
server.listen(0, "127.0.0.1", async () => {
    const at = `http://127.0.0.1:${server.address().port}/`;
    const post = async (name, body, more = {}) => { const r = await fetch(at, { method: "POST", body, ...more }); console.log(name, r.status, await r.text()); };
    await post("text", "ab");
    await post("bytes", new Uint8Array([97, 98, 99]));
    await post("parameters", new URLSearchParams({ a: "b c" }));
    await post("blob", new Blob(["one", "two"]));
    await post("large", "x".repeat(300000));
    await post("stream", new ReadableStream({ start(c) { c.enqueue(Buffer.from("s1")); c.enqueue(Buffer.from("s2")); c.close(); } }), { duplex: "half" });
    const form = new FormData(); form.set("k", "v");
    const r = await fetch(at, { method: "POST", body: form }); console.log("form", r.status, (await r.text()).startsWith("POST "));
    server.close();
});
