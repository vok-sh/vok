// process.getActiveResourcesInfo names what keeps the loop alive.
const count = (name) => process.getActiveResourcesInfo().filter((x) => x === name).length;
const none = [count("Timeout"), count("Immediate")];
const t = setTimeout(() => {}, 5), u = setTimeout(() => {}, 5); u.unref(); setImmediate(() => {});
const some = [count("Timeout"), count("Immediate")];
clearTimeout(t); console.log(none.join(), some.join(), count("Timeout"), Array.isArray(process.getActiveResourcesInfo()));
process.on("exit", () => console.log(count("Timeout"), count("Immediate")));
