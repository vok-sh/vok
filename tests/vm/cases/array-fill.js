// Array.prototype.fill and the methods that write by index: holes, setters, frozen and extended arrays, subclasses.
const show = (...a) => console.log(...a.map(x => JSON.stringify(x)));
const n = 40;
show(new Array(n).fill(7).every(x => x === 7), new Array(n).fill({}).length, Object.keys(new Array(n).fill(1)).length);
const part = new Array(n).fill(1, 10, 35); show(part.filter(() => true).length, 9 in part, 10 in part, 34 in part, 35 in part);
const tail = new Array(n).fill(2, -20); show(tail.indexOf(2), tail.length); tail.push(3); show(tail.length, tail[n], Object.keys(tail).length);
const full = Array.from({ length: n }, (_, i) => i); full.fill(5, 3, 30); show(full);
const mixed = new Array(n); mixed[20] = "x"; mixed.note = "kept"; mixed.fill(0); show(mixed[20], mixed.note, Object.keys(mixed).length);
const young = new Array(3000).fill(null).map((_, i) => ({ i })); const old = new Array(3000); old.fill(young[5]); show(old[2999].i, old[0] === old[2999]);
class Row extends Array { get kind() { return "row"; } } const row = new Row(n).fill(4); show(row.length, row[39], row.kind, row instanceof Row);
const frozen = Object.freeze(Array.from({ length: n }, () => 1)); try { frozen.fill(2); } catch (e) { show(e.name, frozen[0]); }
const fixed = Object.preventExtensions(new Array(n)); try { fixed.fill(2); } catch (e) { show(e.name, 0 in fixed); }
const lone = new Array(n); Object.defineProperty(lone, 25, { get() { return "got"; }, set(v) { show("own setter", v); } }); lone.fill(6); show(lone[25], lone[26]);
const back = Array.from({ length: n }, (_, i) => i).reverse(); show(back[0], back[39]); back.sort((a, b) => a - b); show(back[0], back[39]);
back.unshift("first"); back.splice(1, 2, "a", "b", "c"); show(back.slice(0, 6), back.length); back.copyWithin(0, 30); show(back[0], back.length);
Object.defineProperty(Array.prototype, 30, { configurable: true, get() { return "proto"; }, set(v) { show("inherited setter", v); } });
const under = new Array(n).fill(8); show(under[29], under[30], under[31], Object.keys(under).length); delete Array.prototype[30];
Object.prototype[12] = "low"; const holes = new Array(n); show(holes[12]); holes.fill(9); show(holes[12]); delete Object.prototype[12];
const like = { length: 20 }; Array.prototype.fill.call(like, 1); show(like[0], like[19], Object.keys(like).length);
const huge = []; huge.length = 4294967295; try { huge.fill(1, 4294967290); show(huge[4294967294], Object.keys(huge).length); } catch (e) { show(e.name); }
