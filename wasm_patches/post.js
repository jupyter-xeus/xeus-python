// Emscripten has a bug where it accidentally exposes an empty object as Module.ERRNO_CODES
Module.ERRNO_CODES = ERRNO_CODES;

// How the loaders of the kernel (jupyterlite-xeus, xeus-runner; both via
// mambajs) start python once they filled the file system:
// `await Module.init_phase_1(prefix, pythonVersion, verbose)`, then
// `Module.init_phase_2(...)`. pyjs >= 5 has one synchronous function for
// that, `Module.startPython()`.
//
// TODO: only shims for these loaders. Once they call `Module.startPython()`
// themselves (upstream: mambajs' `bootstrapPython`, jupyterlite-xeus,
// xeus-runner), both functions can be removed.
Module['init_phase_1'] = async function(prefix, python_version, verbose) {
    Module.startPython({env: {PYTHONHOME: prefix}});
};

Module['init_phase_2'] = function(prefix, python_version, verbose) {
};
