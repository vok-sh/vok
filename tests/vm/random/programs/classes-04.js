// Subclassing Map and Set with capacity bounds, stats, and super calls.
class LruMap extends Map {
  #limit;
  #evictions = 0;

  constructor(limit, entries) {
    super();
    this.#limit = limit;
    if (entries) {
      for (const [k, v] of entries) this.set(k, v);
    }
  }

  get(key) {
    if (!super.has(key)) return undefined;
    const val = super.get(key);
    super.delete(key);
    super.set(key, val);
    return val;
  }

  set(key, value) {
    if (super.has(key)) {
      super.delete(key);
    } else if (this.size >= this.#limit) {
      const oldest = this.keys().next().value;
      super.delete(oldest);
      this.#evictions++;
    }
    return super.set(key, value);
  }

  get evictions() {
    return this.#evictions;
  }

  snapshot() {
    return Array.from(this.entries()).map(([k, v]) => `${k}=${v}`).join(",");
  }
}

class TagSet extends Set {
  #normalized = 0;

  constructor(items) {
    super();
    if (items) {
      for (const item of items) this.add(item);
    }
  }

  add(tag) {
    const clean = String(tag).trim().toLowerCase();
    if (clean !== tag) this.#normalized++;
    return super.add(clean);
  }

  has(tag) {
    return super.has(String(tag).trim().toLowerCase());
  }

  get normalizedCount() {
    return this.#normalized;
  }
}

const cache = new LruMap(3, [["a", 1], ["b", 2], ["c", 3]]);
console.log("init:", cache.snapshot(), "size:", cache.size, "ev:", cache.evictions);
console.log("touch a:", cache.get("a"));
cache.set("d", 4);
console.log("after d:", cache.snapshot(), "ev:", cache.evictions);
cache.set("c", 30).set("e", 5);
console.log("after c,e:", cache.snapshot(), "ev:", cache.evictions, "isMap:", cache instanceof Map);

const tags = new TagSet([" JS ", "Vok", "js", "  VM  "]);
tags.add("RUNTIME");
console.log("tags:", Array.from(tags).join("|"), "size:", tags.size, "norm:", tags.normalizedCount);
console.log("has:", tags.has("VOK"), tags.has("  vm "), tags.has("missing"), "isSet:", tags instanceof Set);
