/***************************************************************************
* Copyright (c) 2018, Martin Renou, Johan Mabille, Sylvain Corlay, and     *
* Wolf Vollprecht                                                          *
* Copyright (c) 2018, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#ifndef XPYT_DEBUGGER_HPP
#define XPYT_DEBUGGER_HPP

#ifdef __GNUC__
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wattributes"
#endif

#include <memory>
#include <string>

#include "nlohmann/json.hpp"
#include "pybind11/pybind11.h"
#include "xeus/xeus_context.hpp"
#include "xeus/xkernel_configuration.hpp"
#include "xeus_python_config.hpp"

#ifdef __EMSCRIPTEN__
#include "xeus/xdebugger_emscripten.hpp"
#else
#include "xeus-zmq/xdebugger_zmq.hpp"
#endif

namespace py = pybind11;

namespace xpyt
{

#ifdef __EMSCRIPTEN__
    using debugger_base = xeus::xdebugger_emscripten;
#else
    using debugger_base = xeus::xdebugger_zmq;
#endif

    // The debugger of xeus-python: the DAP requests are handled in process
    // by the Python debugger (xeus_python_shell.debugger.XDebugger, built on
    // swatter), which sends its events back through post_event.
    //
    // In a native kernel, the control channel has its own thread, and the
    // Python debugger runs in its threaded mode. In JupyterLite, there is a
    // single thread, which runs the cells: while a cell is stopped, that
    // thread waits in the Python debugger, which gets the next control
    // messages through process_control_message.
    class XEUS_PYTHON_API debugger : public debugger_base
    {
    public:

        using base_type = debugger_base;

        debugger(py::dict globals,
                 xeus::xcontext& context,
                 const xeus::xkernel_configuration& config,
                 const std::string& user_name,
                 const std::string& session_id,
                 const nl::json& debugger_config);

        virtual ~debugger();

    private:

        bool start() override;
        void stop() override;
        xeus::xdebugger_info get_debugger_info() const override;
        std::string get_cell_temporary_file(const std::string& code) const override;
        nl::json forward_request(const nl::json& message) override;

        // Requires the GIL
        py::object get_python_debugger();
        // Stops the event handling of the base class (and joins the event
        // thread of a native kernel); the GIL must not be held meanwhile,
        // since that thread may be waiting for it.
        void stop_event_handling();

        py::dict m_global_dict;
        py::object m_pydebugger;
    };

    XEUS_PYTHON_API XPYT_FORCE_PYBIND11_EXPORT
    std::unique_ptr<xeus::xdebugger> make_python_debugger(py::dict globals,
                                                          xeus::xcontext& context,
                                                          const xeus::xkernel_configuration& config,
                                                          const std::string& user_name,
                                                          const std::string& session_id,
                                                          const nl::json& debugger_config);

    // Same as above with the globals of __main__, and the signature of the
    // debugger builders of xeus (e.g. for xeus::export_kernel in JupyterLite).
    XEUS_PYTHON_API XPYT_FORCE_PYBIND11_EXPORT
    std::unique_ptr<xeus::xdebugger> make_python_debugger(xeus::xcontext& context,
                                                          const xeus::xkernel_configuration& config,
                                                          const std::string& user_name,
                                                          const std::string& session_id,
                                                          const nl::json& debugger_config);
}

#ifdef __GNUC__
    #pragma GCC diagnostic pop
#endif

#endif
