/***************************************************************************
* Copyright (c) 2018, Martin Renou, Johan Mabille, Sylvain Corlay,         *
* Wolf Vollprecht and Thorsten Beier                                       *
* Copyright (c) 2018, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "xeus/xinterpreter.hpp"
#include "xeus/xsystem.hpp"

#include <stdexcept>

#include "pybind11/functional.h"
#include "pyjs/pyjs.h"

#include "xeus-python/xinterpreter.hpp"
#include "xeus-python/xinterpreter_wasm.hpp"

namespace py = pybind11;

namespace xpyt
{
    namespace
    {
        // Starts python with pyjs in it and returns the globals the kernel
        // runs code in. The kernel is created (`new Module.xkernel(...)`)
        // once the loader has filled the file system with the python
        // environment, so the loader needs no python specific step.
        // Python's prefix is PYTHONHOME if the loader set it, else "/".
        // Does nothing if python is already running.
        py::dict start_python()
        {
            if (pyjs_initialize(nullptr) != 0)
            {
                throw std::runtime_error("xeus-python: python did not start (see the console)");
            }
            return py::globals();
        }
    }

    wasm_interpreter::wasm_interpreter()
        : interpreter(start_python(), true, true)
    {
        m_release_gil_at_startup = false;
    }

    wasm_interpreter::~wasm_interpreter()
    {
    }

    void wasm_interpreter::configure_impl()
    {
        interpreter::configure_impl();

        py::gil_scoped_acquire acquire;
        py::module::import("pyjs");
    }

    bool wasm_interpreter::use_jedi_for_completion() const
    {
        return false;
    }
}
