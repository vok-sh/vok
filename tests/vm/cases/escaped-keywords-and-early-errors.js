function expectSyntaxError(src) {
  try {
    new Function(src);
    return 'NO_THROW';
  } catch (e) {
    return e instanceof SyntaxError ? 'SyntaxError' : String(e);
  }
}

// 1. Escaped reserved words in labels, arrow params, shorthand object, and function names
console.log('label-escaped', expectSyntaxError('b\\u0072eak: ;'));
console.log('break-escaped', expectSyntaxError('while (false) { break b\\u0072eak; }'));
console.log('arrow-escaped', expectSyntaxError('const f = c\\u006fnst => 1;'));
console.log('shorthand-escaped', expectSyntaxError('const o = { c\\u006fnst };'));
console.log('shorthand-default-escaped', expectSyntaxError('({ c\\u006fnst = 1 } = {});'));
console.log('async-fn-name-await', expectSyntaxError('const f = async function await() {};'));
console.log('gen-fn-name-yield', expectSyntaxError('const f = function* yield() {};'));

// 2. Illegal await/yield as binding/label in async/generator functions
console.log('async-await-label', expectSyntaxError('async function f() { await: ; }'));
console.log('async-await-escaped-label', expectSyntaxError('async function f() { aw\\u0061it: ; }'));
console.log('gen-yield-label', expectSyntaxError('function* g() { yield: ; }'));
console.log('gen-yield-escaped-label', expectSyntaxError('function* g() { yi\\u0065ld: ; }'));

// 3. Invalid super() and super.prop
console.log('super-call-in-method', expectSyntaxError('class A {} class B extends A { m() { super(); } }'));
console.log('super-call-in-base-ctor', expectSyntaxError('class A { constructor() { super(); } }'));
console.log('super-call-in-field', expectSyntaxError('class A {} class B extends A { x = super(); }'));
console.log('super-prop-in-fn', expectSyntaxError('function f() { return super.x; }'));

// 4. arguments in class field initializers and static blocks (including inside arrows)
console.log('field-arguments', expectSyntaxError('class C { x = arguments; }'));
console.log('field-arrow-arguments', expectSyntaxError('class C { x = () => arguments; }'));
console.log('static-block-arguments', expectSyntaxError('class C { static { arguments; } }'));
console.log('static-block-arrow-arguments', expectSyntaxError('class C { static { (() => arguments)(); } }'));

// 5. Valid cases must still work
class Base {
  constructor(v) { this.v = v; }
  getVal() { return this.v; }
}
class Sub extends Base {
  x = (() => { function inner() { return arguments.length; } return inner(1, 2); })();
  constructor(v) { super(v + 1); }
  getVal() { return super.getVal() + this.x; }
}
const s = new Sub(10);
console.log('valid-class', s.getVal());
// 6. Non-generator/non-async function expression binding identifier in generator/async
console.log('gen-fn-expr-named-yield', Function('function* g() { return (function yield() { return 1; })(); } return g().next().value;')());
console.log('async-fn-expr-named-await', typeof Function('async function a() { return (function await() { return 2; })(); } return a;')());

// 7. Top-level super() / super.x and await/yield in default parameters (early SyntaxError)
function expectEvalSyntaxError(src) {
  try {
    (0, eval)(src);
    return 'NO_THROW';
  } catch (e) {
    return e instanceof SyntaxError ? 'SyntaxError' : String(e);
  }
}
console.log('top-super-call', expectEvalSyntaxError('if (false) super();'));
console.log('top-super-member', expectEvalSyntaxError('if (false) super.x;'));
console.log('top-super-index', expectEvalSyntaxError('if (false) super[0];'));
console.log('top-arrow-super-call', expectEvalSyntaxError('() => super();'));
console.log('top-arrow-super-member', expectEvalSyntaxError('() => super.x;'));
console.log('async-param-await', expectEvalSyntaxError('async function f(x = await 1) {}'));
console.log('async-param-await-obj', expectEvalSyntaxError('async function f({ a = await 1 }) {}'));
console.log('async-arrow-param-await', expectEvalSyntaxError('async (x = await 1) => {}'));
console.log('async-gen-param-await', expectEvalSyntaxError('async function* g(x = await 1) {}'));
console.log('async-param-restore', expectEvalSyntaxError('async function f(x = () => 1, y = await 2) {}'));
console.log('gen-param-yield', expectEvalSyntaxError('function* g(x = yield 1) {}'));
console.log('gen-param-yield-obj', expectEvalSyntaxError('function* g({ a = yield 1 }) {}'));
console.log('async-gen-param-yield', expectEvalSyntaxError('async function* g(x = yield 1) {}'));
console.log('gen-param-restore', expectEvalSyntaxError('function* g(x = () => 1, y = yield 2) {}'));
console.log('valid-async-param-nested', expectEvalSyntaxError('async function f(x = async () => await 1) {}'));
console.log('valid-gen-param-nested', expectEvalSyntaxError('function* g(x = function*() { yield 1; }) {}'));
