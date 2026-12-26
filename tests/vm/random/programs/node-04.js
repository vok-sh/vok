// Node events module: EventEmitter ordering, once, prepend, removal, error, events.once.
const { EventEmitter, once } = require("node:events");

const ee = new EventEmitter();
const log = [];

ee.on("newListener", (ev) => {
  if (ev !== "removeListener") log.push("add:" + ev);
});
ee.on("removeListener", (ev) => {
  log.push("rem:" + ev);
});

const f1 = (x) => log.push("f1:" + x);
const f2 = (x) => log.push("f2:" + x);
const fPre = (x) => log.push("pre:" + x);
const fOnce = (x) => log.push("once:" + x);

ee.on("data", f1);
ee.once("data", fOnce);
ee.on("data", f2);
ee.prependListener("data", fPre);

console.log("count1:", ee.listenerCount("data"), "names:", ee.eventNames().join(","));
console.log("emit1:", ee.emit("data", "A"));
console.log("count2:", ee.listenerCount("data"));
console.log("emit2:", ee.emit("data", "B"));

// Listener mutating listeners during emit must not affect current emit snapshot
const snap = new EventEmitter();
const snapLog = [];
const second = () => snapLog.push("second");
snap.on("go", () => {
  snapLog.push("first");
  snap.off("go", second);
  snap.on("go", () => snapLog.push("added-late"));
});
snap.on("go", second);
snap.emit("go");
snap.emit("go");
console.log("snap:", snapLog.join(","));

// Unhandled 'error' event throws
const errEe = new EventEmitter();
try {
  errEe.emit("error", new Error("unhandled-boom"));
  console.log("err-no-throw");
} catch (e) {
  console.log("err-threw:", e.message);
}
errEe.on("error", (e) => console.log("err-handled:", e.message));
errEe.emit("error", new Error("handled-ok"));

// removeAllListeners
ee.off("data", f1);
console.log("count3:", ee.listenerCount("data"));
ee.removeAllListeners("data");
console.log("count4:", ee.listenerCount("data"));

// events.once async helper
async function testOnce() {
  const asyncEe = new EventEmitter();
  const p = once(asyncEe, "ready");
  Promise.resolve().then(() => asyncEe.emit("ready", 10, 20));
  const args = await p;
  console.log("once-async:", args.join(","));
  console.log("log:", log.join(" | "));
}
testOnce();
