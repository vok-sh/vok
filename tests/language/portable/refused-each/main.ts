// A forEach that is no statement runs over what was there when it began: one that adds to the map says so, and does not differ from Node
// in silence.
const m = new Map<number, number>([[1, 1]]);
function go(on: boolean): void { on && m.forEach((v, k) => { if (k < 5) { m.set(k + 1, v); } }); }
go(true);
console.log(m.size);
