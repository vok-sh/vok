// Node runs no decorators: pass the value to a function.
function dec<T>(c: T): T { return c; }
@dec
class Box { value = 1; }
console.log(new Box().value);
