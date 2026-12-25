// A value of JSON.parse with no type reads as in Node: its lists run in a loop, a key may have any name, and its text is JavaScript's.
const text = '{"items":[{"n":1.5},{"n":"2"}],"kind":"key","values":7,"text":"t","a":[3,1],"t":"h\\u00e9y","o":{"x":1,"a b":[true,null]},"b":true,"length":9}';
const d = JSON.parse(text);
let sum = 0.5;
for (const it of d.items) { sum += Number(it.n); }
console.log(sum, d.items.length, d.t.length, d.length);
console.log([...d.a].length, Array.from(d.a).length);
for (const c of d.t) { console.log(String(c)); }
for (const row of JSON.parse("[[1,2],[3]]")) { for (const x of row) { console.log(Number(x)); } }
console.log(d.kind, d.values, d.text);
console.log(`${d.a}|${d.o}|${d.b}|${d.t}|${d.items}`);
console.log(String(d.a), d.a.toString(), String(JSON.parse("[1,[2,null],null,\"x\"]")), String(d.o));
console.log(Number(d.b), Number(d.a), Number(d.o), Number(JSON.parse("\" 12 \"")), Number(JSON.parse("[]")), Number(JSON.parse("[\"4\"]")), Number(d.t));
