// Coroutine state machine with bidirectional next(v), throw(e), and return(v).
const events = [];

function* parser() {
  let acc = 0;
  try {
    while (true) {
      let cmd;
      try {
        cmd = yield acc;
      } catch (e) {
        events.push(`caught:${e.message}`);
        if (e.message === "fatal") throw new RangeError("aborted");
        acc = 0;
        continue;
      }
      if (cmd === "done") return `final:${acc}`;
      if (typeof cmd === "number") {
        acc += cmd;
        events.push(`add:${cmd}->${acc}`);
      } else {
        events.push(`skip:${cmd}`);
      }
    }
  } finally {
    events.push(`finally:${acc}`);
  }
}

const p = parser();
console.log("start:", JSON.stringify(p.next()));
console.log("n1:", JSON.stringify(p.next(10)));
console.log("n2:", JSON.stringify(p.next(25)));
console.log("reset:", JSON.stringify(p.throw(new Error("reset"))));
console.log("n3:", JSON.stringify(p.next(7)));
console.log("done:", JSON.stringify(p.next("done")));
console.log("after:", JSON.stringify(p.next(99)));
console.log("events1:", events.join(" | "));

events.length = 0;
const p2 = parser();
p2.next();
p2.next(5);
try {
  p2.throw(new Error("fatal"));
} catch (e) {
  console.log("fatal caught:", e.name, e.message);
}
console.log("p2 after fatal:", JSON.stringify(p2.next()));
console.log("events2:", events.join(" | "));

function* yieldInFinally() {
  try {
    yield 1;
    yield 2;
  } finally {
    yield "cleaning";
  }
}

const yf = yieldInFinally();
console.log("yf1:", JSON.stringify(yf.next()));
console.log("yf.ret:", JSON.stringify(yf.return("bye")));
console.log("yf.after:", JSON.stringify(yf.next()));
