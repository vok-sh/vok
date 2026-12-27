function sloppy(a, b) {
  a = 100;
  arguments[1] = 200;
  return [arguments[0], b, arguments.length];
}
function partial(a, b) {
  b = 50;
  return [arguments[0], arguments[1], arguments.length, b];
}
function withDefault(a, b = 2) {
  a = 100;
  return [arguments[0], arguments[1], arguments.length];
}
function strictFn(a, b) {
  "use strict";
  a = 100;
  return [arguments[0], arguments[1], arguments.length];
}
console.log(sloppy(1, 2).join(","));
console.log(partial(1).join(","));
console.log(withDefault(1).join(","));
console.log(strictFn(1, 2).join(","));
