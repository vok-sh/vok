// console.log of a value of JSON.parse with no type shows the value it stands for, as Node does.
const d = JSON.parse('{"items":[{"n":1.5},{"n":"2"}],"a":[3,1],"t":"h\\u00e9y","o":{"x":1,"a b":[true,null]},"b":true}');
console.log(d.a, d.o, d.t, d.b);
console.log(d);
console.log(d.items[0], d.items);
console.log("%s %d", d.t, d.a[0]);
