// A function that propagates a failure declares Throws<T, E> in its signature; a try over a non-throwing caller is E_DEAD_CATCH.
function fail(): number { throw "bad"; }
function wrap(): number { return fail(); }
try { console.log(wrap()); } catch (e) { console.log("caught", e); }
