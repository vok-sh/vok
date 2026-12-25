const s = Symbol("s"), t = Symbol(); const n = (k) => { const o = { [k]: () => 1, }; return o[k].name; };
console.log(n("a"), n(s), n(t) === "", n(3));
const m = (k) => { const o = { [k]() {}, get [k + "g"]() { return 1; }, set [k + "g"](v) {} }; const d = Object.getOwnPropertyDescriptor(o, k + "g"); return [o[k].name, d.get.name, d.set.name]; };
console.log(m("a"));
const c = (k) => { const o = { [k]: class {}, [k + 1]: function () {}, [k + 2]: class { static name = "own"; }, [k + 3]: function* () {}, [k + 4]: async () => {} }; return Object.values(o).map((f) => f.name); };
console.log(c("a"));
class K { [s]() {} static [t]() {} get ["q"]() { return 1; } static f = () => 1; ["g"] = () => 2; [s] = () => 3; static [s] = function () {}; #p = () => 4; p() { return this.#p.name; } }
console.log(K.prototype[s].name, K[t].name === "", K.f.name, new K().g.name, new K()[s].name, K[s].name, new K().p(), Object.getOwnPropertyDescriptor(K.prototype, "q").get.name);
const { [String("z")]: z = () => 1 } = {}; const [y = class {}] = []; let x; ({ x = () => 1 } = {}); let w; w ??= () => 1; console.log(z.name, y.name, x.name, w.name);
const o = { [s]: 1, b: 2, 1: 3, [t]: 4, a: 5, 0: 6 };
console.log(Reflect.ownKeys(o), Object.getOwnPropertySymbols(o).length, Reflect.ownKeys(Object.assign({}, { ...o })), Reflect.ownKeys(Object.getOwnPropertyDescriptors(o)));
class Q { static [s] = 1; static a = 2; static b() {} } console.log(Reflect.ownKeys(Q));
const proxy = new Proxy({ [s]: 1, a: 2 }, {}); console.log(Reflect.ownKeys(proxy), o);
