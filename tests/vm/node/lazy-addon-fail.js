// A native addon that cannot load fails with ERR_DLOPEN_FAILED (loading .node starts Node's process.dlopen lazily).
try { require('../cases/modules/addon.node'); } catch (e) { console.log(e.code); }
