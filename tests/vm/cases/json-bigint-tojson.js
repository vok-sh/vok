BigInt.prototype.toJSON = function (key) {
  return key + ":" + this.toString() + "n";
};
console.log(JSON.stringify(123n));
console.log(JSON.stringify({ b: 456n, arr: [7n, Object(8n)] }));

BigInt.prototype.toJSON = function () {
  return undefined;
};
console.log(JSON.stringify({ a: 1n, b: 2 }));
console.log(JSON.stringify([1n, 2]));

delete BigInt.prototype.toJSON;
try {
  JSON.stringify(1n);
  console.log("unexpected");
} catch (e) {
  console.log(e.name);
}
