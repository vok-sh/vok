const L = []; const k = (n) => ({ toString() { L.push(n); return n; } }); const n = (x) => { L.push("v" + x); return x; };
const take = () => L.splice(0).join();
const o = { [k("a")]: n(1), [k("b")]: n(2), [k("c")]() {}, get [k("d")]() { return 1; } }; console.log(take(), Object.keys(o).join());
class A { [k("a")] = n(1); static [k("b")] = n(2); [k("c")]() {} static { L.push("block"); } static [k("d")]() {} [k("e")]; } console.log(take()); new A(); new A(); console.log(take(), Object.keys(new A()).join()); take();
const { [k("x")]: x = n(5), [k("y")]: y, ...r } = { x: undefined, y: 2, z: 3 }; console.log(take(), x, y, JSON.stringify(r));
class B { static length() {} static name = 3; static length = 5; static m() {} static m = 2; } console.log(Object.keys(B).join(), B.name, B.length, JSON.stringify(Object.getOwnPropertyDescriptors(B)));
class C { static name() { return "n"; } } console.log(C.name(), Object.keys(C).join());
const p = { get a() { return 1; }, a: 2 }; const q = { a: 1, get a() { return 3; } }; const w = { a: 1, set a(v) {} }; console.log(p.a, q.a, w.a, JSON.stringify(Object.getOwnPropertyDescriptors(p)));
let u = "a"; const s1 = {}; const { [u]: v1, ...r1 } = { a: 1, b: 2 }; ({ [u]: u, ...s1.r } = { a: 1, b: 2 }); console.log(v1, JSON.stringify(r1), u, JSON.stringify(s1));
