// Subclassing Error with cause chains, private fields, and structured formatting.
class AppError extends Error {
  #code;
  #retryable;

  constructor(code, message, options = {}) {
    super(message, options.cause !== undefined ? { cause: options.cause } : undefined);
    this.name = new.target.name;
    this.#code = code;
    this.#retryable = Boolean(options.retryable);
  }

  get code() {
    return this.#code;
  }

  get retryable() {
    return this.#retryable;
  }

  chain() {
    const out = [];
    let cur = this;
    while (cur) {
      out.push(`${cur.name}:${cur.message}`);
      cur = cur.cause;
    }
    return out;
  }
}

class ValidationError extends AppError {
  #fields;
  constructor(fields, message = "validation failed") {
    super("E_INVALID", message, { retryable: false });
    this.#fields = fields.slice();
  }

  get fields() {
    return this.#fields.join(",");
  }
}

class HttpError extends AppError {
  constructor(status, message, cause) {
    super(`HTTP_${status}`, message, { cause, retryable: status >= 500 });
    this.status = status;
  }

  static badGateway(cause) {
    return new HttpError(502, "upstream failed", cause);
  }
}

function validateUser(u) {
  const bad = [];
  if (!u || typeof u.name !== "string" || u.name.length < 2) bad.push("name");
  if (!u || typeof u.age !== "number" || u.age < 0) bad.push("age");
  if (bad.length > 0) throw new ValidationError(bad, "invalid user payload");
  return `${u.name}(${u.age})`;
}

const root = new TypeError("socket closed");
const http = HttpError.badGateway(root);
console.log("http:", http instanceof Error, http instanceof AppError, http instanceof HttpError);
console.log("http props:", http.name, http.code, http.status, http.retryable);
console.log("http chain:", http.chain().join(" -> "));

try {
  validateUser({ name: "A", age: -5 });
} catch (e) {
  console.log("val:", e instanceof ValidationError, e instanceof AppError, e.code, e.fields, e.retryable);
  console.log("val chain:", e.chain().join(" -> "));
}

console.log("ok:", validateUser({ name: "Lin", age: 31 }));
