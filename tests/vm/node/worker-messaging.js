const { MessageChannel, BroadcastChannel, receiveMessageOnPort } = require('worker_threads');

const { port1, port2 } = new MessageChannel();
const ab = new ArrayBuffer(4);
new Uint8Array(ab).set([10, 20, 30, 40]);
const sab = new SharedArrayBuffer(16);
const i32 = new Int32Array(sab);
Atomics.store(i32, 0, 123);

port1.postMessage({ ab, sab, err: new TypeError('boom') }, [ab]);
console.log('detached:', ab.byteLength);
const rec = receiveMessageOnPort(port2);
console.log('recv:', Array.from(new Uint8Array(rec.message.ab)).join(','), Atomics.load(new Int32Array(rec.message.sab), 0), rec.message.err instanceof TypeError, rec.message.err.message);
Atomics.add(new Int32Array(rec.message.sab), 0, 7);
console.log('shared:', Atomics.load(i32, 0));
console.log('empty:', receiveMessageOnPort(port2));
port1.close();
port2.close();

// DataCloneError on missing transferList for MessagePort
const chErr = new MessageChannel();
try {
  chErr.port1.postMessage(chErr.port2);
  console.log('clone-err: none');
} catch (e) {
  console.log('clone-err:', e.name);
}
chErr.port1.close();
chErr.port2.close();

// MessagePort transfer + queued message
const ch2 = new MessageChannel();
const ch3 = new MessageChannel();
const events = [];
let pending = 4;
function done(tag) {
  events.push(tag);
  if (--pending === 0) {
    events.sort();
    for (const e of events) console.log(e);
  }
}
ch2.port2.on('message', (msg) => {
  msg.p.on('message', (v) => {
    done('port:' + msg.tag + ':' + v);
    msg.p.close();
    ch2.port2.close();
    ch2.port1.close();
    ch3.port1.close();
  });
});
ch3.port1.postMessage('queued');
ch2.port1.postMessage({ tag: 'x', p: ch3.port2 }, [ch3.port2]);

// BroadcastChannel
const bc1 = new BroadcastChannel('chan-a');
const bc2 = new BroadcastChannel('chan-a');
const bc3 = new BroadcastChannel('chan-b');
bc1.onmessage = () => done('ERR:self');
bc3.onmessage = () => done('ERR:other');
bc2.onmessage = (ev) => {
  done('bc:' + ev.data.hello);
  bc1.close();
  bc2.close();
  bc3.close();
};
bc1.postMessage({ hello: 'world' });

// Atomics.waitAsync + notify
const w = Atomics.waitAsync(i32, 1, 0, 5000);
w.value.then((r) => done('waitAsync:' + w.async + ':' + r));
setTimeout(() => {
  const n = Atomics.notify(i32, 1, 1);
  if (n !== 1) done('ERR:notify:' + n);
}, 20);

// MessagePort 'close' event fires when closing the port
const chClose = new MessageChannel();
chClose.port1.on('close', () => done('port-closed'));
chClose.port1.close();
chClose.port2.close();
