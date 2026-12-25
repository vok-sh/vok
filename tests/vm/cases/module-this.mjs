// A module has no this.
const T = (n, f) => console.log(n, f());
T("this arrow", () => this === undefined); T("this nested", () => (() => (() => typeof this)())());
T("this in cond", () => { const g = (a) => (a ? (this === undefined || 1.5) : 0); return g(1); });
