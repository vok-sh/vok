// Error.stack is formatted lazily on first access and can be overwritten via its setter.
const e = new TypeError("boom");
e.name = "TypeError [ERR_CUSTOM]";
console.log(e.stack.split("\n")[0]);
e.stack = "custom-stack";
console.log(e.stack);
