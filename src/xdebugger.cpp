/***************************************************************************
* Copyright (c) 2018, Martin Renou, Johan Mabille, Sylvain Corlay, and     *
* Wolf Vollprecht                                                          *
* Copyright (c) 2018, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <functional>
#include <iostream>
#include <string>
#include <utility>

// This must be included BEFORE pybind
// otherwise it fails to build on Windows
// because of the redefinition of snprintf
#include "nlohmann/json.hpp"

#include "pybind11_json/pybind11_json.hpp"

#include "pybind11/pybind11.h"

#include "xeus/xsystem.hpp"

#include "xeus-python/xdebugger.hpp"
#include "xinternal_utils.hpp"

namespace nl = nlohmann;
namespace py = pybind11;

using namespace std::placeholders;

namespace xpyt
{
    namespace
    {
        nl::json make_error_response(const nl::json& message, const std::string& error)
        {
            return {
                {"type", "response"},
                {"request_seq", message["seq"]},
                {"success", false},
                {"command", message["command"]},
                {"message", error}
            };
        }
    }

    debugger::debugger(py::dict globals,
                       xeus::xcontext& context,
                       const xeus::xkernel_configuration& config,
                       const std::string& user_name,
                       const std::string& session_id,
                       const nl::json& /*debugger_config*/)
        : base_type(context, config, user_name, session_id)
        , m_global_dict{globals}
    {
        // Jupyter requests that must work without a debug session
        auto forward = std::bind(&debugger::forward_request, this, _1);
        register_request_handler("inspectVariables", forward, false);
        register_request_handler("richInspectVariables", forward, false);
        register_request_handler("modules", forward, false);
        register_request_handler("copyToGlobals", forward, true);
    }

    debugger::~debugger()
    {
        {
            py::gil_scoped_acquire acquire;
            if (m_pydebugger)
            {
                // Code still traced must not call back into this object.
                m_pydebugger.attr("_send_event") = py::none();
                // Resumes the threads still stopped and stops tracing.
                try
                {
                    m_pydebugger.attr("debugger").attr("stop")();
                }
                catch (py::error_already_set& e)
                {
                    std::clog << "XDEBUGGER: could not stop the debugger: " << e.what() << std::endl;
                }
            }
        }
        // Must be done here: the event thread of a native kernel calls
        // forward_request, which is gone once this destructor returns.
        stop_event_handling();

        // release the Python objects while the GIL is acquired
        py::gil_scoped_acquire acquire;
        m_pydebugger.release().dec_ref();
        m_global_dict.release().dec_ref();
    }

    py::object debugger::get_python_debugger()
    {
        if (!m_pydebugger)
        {
            // Called by any thread producing an event (control thread,
            // stopped or traced threads), with the GIL held. In JupyterLite,
            // the event is handled right away, on this thread, and this may
            // send requests back to the Python debugger (e.g. threads when
            // stopped), which acquire the GIL again.
            auto send_event = py::cpp_function([this](py::object event)
            {
                nl::json message = event;
                py::gil_scoped_release release;
                post_event(std::move(message));
            });
#ifdef __EMSCRIPTEN__
            // Called by the Python debugger while a cell is stopped: has the
            // kernel process the next control message, whose debug requests
            // come back through forward_request.
            auto recv = py::cpp_function([this]() -> py::object
            {
                if (!process_control_message())
                {
                    PyErr_SetString(PyExc_EOFError, "no more control messages");
                    throw py::error_already_set();
                }
                return py::none();
            });
#else
            // The control thread delivers the requests while a cell is stopped.
            py::object recv = py::none();
#endif
            m_pydebugger = py::module::import("xeus_python_shell.debugger")
                .attr("XDebugger")(m_global_dict, send_event, recv);
        }
        return m_pydebugger;
    }

    void debugger::stop_event_handling()
    {
        if (PyGILState_Check())
        {
            py::gil_scoped_release release;
            stop_impl();
        }
        else
        {
            stop_impl();
        }
    }

    nl::json debugger::forward_request(const nl::json& message)
    {
        py::gil_scoped_acquire acquire;
        try
        {
            py::object pymessage = message;
            nl::json reply = get_python_debugger().attr("request")(pymessage);
            return reply;
        }
        catch (py::error_already_set& e)
        {
            return make_error_response(message, e.what());
        }
        catch (std::exception& e)
        {
            // e.g. a response holding an object that cannot be converted to
            // JSON: the request must still get a response.
            return make_error_response(message, e.what());
        }
    }

    bool debugger::start()
    {
        {
            py::gil_scoped_acquire acquire;
            try
            {
                get_python_debugger();
            }
            catch (py::error_already_set& e)
            {
                std::clog << "XDEBUGGER: could not start the debugger: " << e.what() << std::endl;
                return false;
            }
        }

        std::string tmp_folder = get_tmp_prefix();
        xeus::create_directory(tmp_folder);

        start_impl();
        return true;
    }

    void debugger::stop()
    {
        // The disconnect request has been forwarded: the Python debugger
        // has ended its session.
        stop_event_handling();
    }

    xeus::xdebugger_info debugger::get_debugger_info() const
    {
        return xeus::xdebugger_info(xeus::get_tmp_hash_seed(),
                                    get_tmp_prefix(),
                                    get_tmp_suffix(),
                                    true,
                                    {"Python Exceptions"},
                                    true);
    }

    std::string debugger::get_cell_temporary_file(const std::string& code) const
    {
        return get_cell_tmp_file(code);
    }

    std::unique_ptr<xeus::xdebugger> make_python_debugger(py::dict globals,
                                                          xeus::xcontext& context,
                                                          const xeus::xkernel_configuration& config,
                                                          const std::string& user_name,
                                                          const std::string& session_id,
                                                          const nl::json& debugger_config)
    {
        return std::unique_ptr<xeus::xdebugger>(new debugger(globals, context, config,
                                                             user_name, session_id, debugger_config));
    }

    std::unique_ptr<xeus::xdebugger> make_python_debugger(xeus::xcontext& context,
                                                          const xeus::xkernel_configuration& config,
                                                          const std::string& user_name,
                                                          const std::string& session_id,
                                                          const nl::json& debugger_config)
    {
        py::gil_scoped_acquire acquire;
        py::dict globals = py::module::import("__main__").attr("__dict__");
        return make_python_debugger(globals, context, config, user_name, session_id, debugger_config);
    }
}
