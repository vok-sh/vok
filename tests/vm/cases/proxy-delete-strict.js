const p = new Proxy({ a: 1, b: 2 }, {
  deleteProperty(t, k) {
    if (k === "a") return false;
    return delete t[k];
  },
});

console.log(delete p.a);
console.log(delete p["a"]);
console.log(delete p.b);

function strictDelProp() {
  "use strict";
  try {
    delete p.a;
    return "no-throw";
  } catch (e) {
    return e.name;
  }
}

function strictDelElem(k) {
  "use strict";
  try {
    delete p[k];
    return "no-throw";
  } catch (e) {
    return e.name;
  }
}

console.log(strictDelProp());
console.log(strictDelElem("a"));
