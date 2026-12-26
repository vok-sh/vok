// JSON.stringify passes property key ("" at root, property name, or array index string) to toJSON.
const root = {
  toJSON(key) {
    return "root:" + JSON.stringify(key);
  },
};
console.log(JSON.stringify(root));

const nested = {
  child: {
    v: 42,
    toJSON(key) {
      return `${key}=${this.v}`;
    },
  },
  list: [
    { toJSON(key) { return `i:${key}`; } },
    { toJSON(key) { return `i:${key}`; } },
  ],
};
console.log(JSON.stringify(nested));
