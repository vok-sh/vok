// A sloppy function called on a primitive has an object around it as its this; a strict one has the primitive.
function sloppy() { return typeof this; }
function strict() { "use strict"; return typeof this; }
for (const v of [1, "a", true, 5n, Symbol()]) { console.log(sloppy.call(v), strict.call(v), sloppy.apply(v), sloppy.bind(v)()); }
[1].forEach(function () { console.log(typeof this, this.valueOf(), this === this, (() => this === this)()); }, "yes");
String.prototype.own = function () { return typeof this + this.length; }; Object.defineProperty(Number.prototype, "twice", { get() { return typeof this + this * 2; } });
console.log("abc".own(), (4).twice, sloppy() === typeof globalThis);
let n = 0; for (let i = 0; i < 3000; i++) { if (sloppy.call(i) === "object" && strict.call(i) === "number") n++; } console.log(n);
