/***************************************************************************
* Copyright (c) 2021, Thorsten Beier                                       *                                                       *
* Copyright (c) 2021, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <memory>

#include <emscripten/bind.h>

#include "xeus/xembind.hpp"
#include "xeus-python/xdebugger.hpp"
#include "xeus-python/xinterpreter_wasm.hpp"

// pyjs (>= 6) needs no code here: libpyjs brings the module `pyjs_core` and
// its JavaScript side. Python itself is started when the kernel is created
// (wasm_interpreter), once the loader filled the file system.
EMSCRIPTEN_BINDINGS(my_module) {
    xeus::export_core();
    using interpreter_type = xpyt::wasm_interpreter;
    //xeus::export_kernel<interpreter_type>("xkernel");
    xeus::export_kernel<interpreter_type,
                        &xeus::default_builder<interpreter_type>,
                        &xpyt::make_python_debugger>("xkernel");
}
