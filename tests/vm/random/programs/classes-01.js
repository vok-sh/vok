// Real-world ledger with private fields, private methods, brand checks, and static blocks.
class Account {
  static #nextId = 1000;
  static #registry = new Map();
  static defaultCurrency = "USD";

  static {
    Account.#registry.set("SYSTEM", 0);
    Account.defaultCurrency = "USD";
  }

  #id;
  #owner;
  #balance = 0;
  #ledger = [];

  constructor(owner, initial = 0) {
    this.#id = Account.#nextId++;
    this.#owner = owner;
    this.#depositInternal(initial, "open");
    Account.#registry.set(owner, this.#id);
  }

  #depositInternal(amount, memo) {
    if (amount < 0) throw new RangeError("negative deposit");
    this.#balance += amount;
    this.#ledger.push({ kind: "credit", amount, memo, after: this.#balance });
  }

  get #summary() {
    return `${this.#owner}#${this.#id}:${this.#balance}`;
  }

  set #checkedBalance(v) {
    if (v < 0) throw new RangeError("overdraft");
    this.#balance = v;
  }

  deposit(amount, memo = "deposit") {
    this.#depositInternal(amount, memo);
    return this;
  }

  withdraw(amount, memo = "withdraw") {
    if (amount < 0) throw new RangeError("negative withdraw");
    this.#checkedBalance = this.#balance - amount;
    this.#ledger.push({ kind: "debit", amount, memo, after: this.#balance });
    return this;
  }

  get balance() {
    return this.#balance;
  }

  describe() {
    return `${this.#summary} (${this.#ledger.length} entries)`;
  }

  static isAccount(x) {
    return x !== null && typeof x === "object" && #balance in x;
  }

  static count() {
    return Account.#registry.size;
  }
}

class SavingsAccount extends Account {
  #rate;
  constructor(owner, initial, rate = 0.05) {
    super(owner, initial);
    this.#rate = rate;
  }

  applyInterest() {
    const interest = Math.floor(this.balance * this.#rate);
    this.deposit(interest, "interest");
    return interest;
  }

  static isSavings(x) {
    return x !== null && typeof x === "object" && #rate in x;
  }
}

const a = new Account("Ada", 500);
a.deposit(250, "bonus").withdraw(100, "books");
const s = new SavingsAccount("Grace", 1000, 0.1);
const earned = s.applyInterest();
s.withdraw(200, "hardware");

console.log(a.describe());
console.log(s.describe(), "earned:", earned);
console.log("brands:", Account.isAccount(a), Account.isAccount(s), Account.isAccount({}), SavingsAccount.isSavings(a), SavingsAccount.isSavings(s));
console.log("count:", Account.count(), "currency:", Account.defaultCurrency);

try {
  a.withdraw(9999);
} catch (e) {
  console.log("caught:", e.name, e.message);
}
