// Date.prototype.toUTCString pads negative years to 4 digits (ECMA-262).
const d1 = new Date(Date.UTC(-1, 5, 15, 6, 7, 8));
const d2 = new Date(Date.UTC(-12345, 0, 1, 0, 0, 0));
console.log(d1.toUTCString());
console.log(d1.toISOString());
console.log(d2.toUTCString());
console.log(d2.toISOString());
