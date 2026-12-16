// Emscripten has a bug where it accidentally exposes an empty object as Module.ERRNO_CODES
Module.ERRNO_CODES = ERRNO_CODES;

// Python is started from C++ when the kernel is created (wasm_interpreter,
// src/xinterpreter_wasm.cpp): a loader only fills the file system and creates
// the kernel, as for any other xeus kernel.
//
// TODO: empty shims. Released loaders (mambajs' `bootstrapPython`, used by
// jupyterlite-xeus and xeus-runner) still call these two functions of older
// pyjs versions for the kernel `xpython`. Once that python specific step is
// removed upstream, both can go away. For jupyterlite-xeus that is done in
// https://github.com/DerThorsten/jupyterlite-xeus-loader/tree/pyjs6
Module['init_phase_1'] = async function() {};
Module['init_phase_2'] = function() {};
