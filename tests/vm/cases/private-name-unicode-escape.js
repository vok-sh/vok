class C {
  #\u{6F} = 42;
  #\u{70}() { return this.#o; }
  get #\u{71}() { return this.#p(); }
  test() {
    return [this.#o, this.#\u{6F}, this.#p(), this.#q, #\u{6F} in this, #o in this];
  }
}
console.log(new C().test().join(","));
