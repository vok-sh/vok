// Nested object and array destructuring with defaults, rest, and computed keys.
const log = [];

function evalOrder(label, val) {
  log.push("eval:" + label);
  return val;
}

const config = {
  host: "db.local",
  port: undefined,
  retries: 0,
  tags: ["primary", , "eu-west"],
  auth: {
    user: "admin",
    tokens: { primary: "tok-1", backup: null },
  },
  extraA: 10,
  extraB: 20,
};

const {
  host,
  port = evalOrder("port", 5432),
  retries = evalOrder("retries", 3),
  tags: [firstTag, secondTag = evalOrder("tag2", "fallback"), ...restTags],
  auth: {
    user: dbUser,
    tokens: { primary, backup = evalOrder("backup", "none"), missing = evalOrder("missing", "def") },
  },
  ...extras
} = config;

console.log("basic:", host, port, retries, firstTag, secondTag, restTags.join(","));
console.log("nested:", dbUser, primary, backup, missing);
console.log("extras:", Object.keys(extras).sort().map((k) => k + "=" + extras[k]).join(","));

// Computed property names with side effects in destructuring
const keyOrder = [];
function key(name) {
  keyOrder.push(name);
  return name;
}
const src = { a: 1, b: undefined, c: 3 };
const {
  [key("a")]: va = evalOrder("va", 10),
  [key("b")]: vb = evalOrder("vb", 20),
  [key("c")]: vc,
} = src;
console.log("computed:", va, vb, vc, "keys:", keyOrder.join(","));

// Assignment destructuring into existing properties and array slots
const target = { x: 0, y: 0, arr: [0, 0, 0] };
let tail;
({ a: target.x, c: target.y } = src);
[target.arr[2], target.arr[0], ...tail] = [100, 200, 300, 400];
console.log("assign:", target.x, target.y, target.arr.join(","), tail.join(","));

// Swapping via array destructuring
let p = "left", q = "right", r = "mid";
[p, q, r] = [q, r, p];
console.log("swap:", p, q, r);

// Null/undefined destructuring throws TypeError
for (const bad of [null, undefined]) {
  try {
    const { a } = bad;
    console.log("unexpected:", a);
  } catch (e) {
    console.log("bad-obj:", bad, e instanceof TypeError);
  }
}

console.log("evalLog:", log.join(","));
