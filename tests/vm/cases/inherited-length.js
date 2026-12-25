// The length and the characters of a string are read-only for an object that inherits them.
const o = Object.create(new String("abc")); o.length = 9; o[1] = "z"; console.log(o.length, Object.keys(o).length, Reflect.set(o, "length", 1));
(function () { "use strict"; for (const k of ["length", 0]) { try { o[k] = 1; console.log("no error"); } catch (e) { console.log(e.name); } } try { o.length = 1; } catch (e) { console.log(e.name); } o[7] = 1; o.size = 2; console.log(Object.keys(o).join()); })();
