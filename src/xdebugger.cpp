/***************************************************************************
* Copyright (c) 2018, Martin Renou, Johan Mabille, Sylvain Corlay, and     *
* Wolf Vollprecht                                                          *
* Copyright (c) 2018, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <fstream>
#include <iostream>

// This must be included BEFORE pybind
// otherwise it fails to build on Windows
// because of the redefinition of snprintf
#include "nlohmann/json.hpp"

#include "pybind11_json/pybind11_json.hpp"

#include "pybind11/pybind11.h"
#include "pybind11/stl.h"
#include "pybind11/embed.h"

#include "xeus/xinterpreter.hpp"
#include "xeus/xeus_context.hpp"
#include "xeus/xsystem.hpp"
#include "xeus-zmq/xmiddleware.hpp"

#include "xeus-python/xdebugger.hpp"
#include "xeus-python/xutils.hpp"
#include "xdebugpy_client.hpp"
#include "xinternal_utils.hpp"

namespace nl = nlohmann;
namespace py = pybind11;

using namespace pybind11::literals;
using namespace std::placeholders;

namespace xpyt
{
    namespace
    {
        // The debugger requests are processed in the control thread, which is
        // a native thread unknown to debugpy. When such a thread runs Python
        // code, pydevd handles it as a regular user thread (a threading._DummyThread)
        // and suspends it with the other threads when a breakpoint is hit. If this
        // happens while a request is being processed (e.g. inspectVariables sent by
        // the frontend when a cell starts executing), the control thread hangs and no
        // further debug request is answered. Since Python 3.13, the dummy thread (and
        // its pydevd state) is not destroyed between two requests, making this more
        // likely to happen.
        //
        // Marking the thread as a pydevd daemon thread prevents pydevd from
        // tracing and suspending it. This must be called with the GIL acquired.
        void disable_debugpy_tracing_for_current_thread()
        {
            py::object thread = py::module::import("threading").attr("current_thread")();
            thread.attr("is_pydev_daemon_thread") = true;
            thread.attr("pydev_do_not_trace") = true;
        }
    }

    debugger::debugger(py::dict globals,
                        xeus::xcontext& context,
                       const xeus::xkernel_configuration& config,
                       const std::string& user_name,
                       const std::string& session_id,
                       const nl::json& debugger_config)
        : xdebugger_base(context)
        , m_global_dict{globals}
        , p_debugpy_client(new xdebugpy_client(context,
                                               config,
                                               xeus::get_socket_linger(),
                                               xdap_tcp_configuration(xeus::dap_tcp_type::client,
                                                                      xeus::dap_init_type::parallel,
                                                                      user_name,
                                                                      session_id),
                                               get_event_callback()))
        , m_debugpy_host("127.0.0.1")
        , m_debugpy_port("")
        , m_debugger_config(debugger_config)
        , m_just_my_code(false)
        , m_filter_internal_frames(true)
    {
        std::cout << "Debugger Config: " << m_debugger_config << std::endl;
        m_debugpy_port = xeus::find_free_port(100, 5678, 5900);
        register_request_handler("inspectVariables", std::bind(&debugger::inspect_variables_request, this, _1), false);
        register_request_handler("richInspectVariables", std::bind(&debugger::rich_inspect_variables_request, this, _1), false);
        register_request_handler("attach", std::bind(&debugger::attach_request, this, _1), true);
        register_request_handler("configurationDone", std::bind(&debugger::configuration_done_request, this, _1), true);
        register_request_handler("copyToGlobals", std::bind(&debugger::copy_to_globals_request, this, _1), true);
        register_request_handler("modules", std::bind(&debugger::modules, this, _1), false);
    }

    debugger::~debugger()
    {
        // release/destroy the debugger python object while GIL is acquired
        pybind11::gil_scoped_acquire gil_lock;
        m_pydebugger.dec_ref();
    }

    nl::json debugger::inspect_variables_request(const nl::json& message)
    {
        py::gil_scoped_acquire acquire;
        disable_debugpy_tracing_for_current_thread();
        py::object pymessage = message;
        nl::json reply = m_pydebugger.attr("inspect_variables")(pymessage);
        return reply;
    }

    nl::json debugger::rich_inspect_variables_request(const nl::json& message)
    {
        nl::json reply = {
            {"type", "response"},
            {"request_seq", message["seq"]},
            {"success", false},
            {"command", message["command"]}
        };

        std::string var_name = message["arguments"]["variableName"].get<std::string>();
        bool valid_name = false;
        {
            py::gil_scoped_acquire acquire;
            disable_debugpy_tracing_for_current_thread();
            py::str py_var_name = py::str(var_name);
            valid_name = PyUnicode_IsIdentifier(py_var_name.ptr()) == 1;
        }
        if (!valid_name)
        {
            reply["body"] = {
                {"data", {}},
                {"metadata", {}}
            };
            if (var_name == "special variables" || var_name == "function variables")
            {
                reply["success"] = true;
            }
            return reply;
        }

        std::string var_repr_data = var_name + "_repr_data";
        std::string var_repr_metadata = var_name + "_repr_metada";

        if (base_type::get_stopped_threads().empty())
        {
            // The code did not hit a breakpoint, we use the interpreter
            // to get the rich representation of the variable
            std::string code = "from IPython import get_ipython;";
            code += var_repr_data + ',' + var_repr_metadata + "= get_ipython().display_formatter.format(" + var_name + ")";
            py::gil_scoped_acquire acquire;
            disable_debugpy_tracing_for_current_thread();
            exec(py::str(code));
        }
        else
        {
            // The code has stopped on a breakpoint, we use the setExpression request
            // to get the rich representation of the variable
            std::string code = "get_ipython().display_formatter.format(" + var_name + ")";
            int frame_id = message["arguments"]["frameId"].get<int>();
            int seq = message["seq"].get<int>();
            nl::json request = {
                {"type", "request"},
                {"command", "evaluate"},
                {"seq", seq+1},
                {"arguments", {
                    {"expression", code},
                    {"frameId", frame_id},
                    {"context", "clipboard"}
                }}
            };
            nl::json request_reply = forward_message(request);
            std::string result = request_reply["body"]["result"];

            py::gil_scoped_acquire acquire;
            disable_debugpy_tracing_for_current_thread();
            py::object variables = m_global_dict;
            try
            {
                py::module ast = py::module::import("ast");
                py::object parsed = ast.attr("literal_eval")(py::str(result));
                py::tuple res_tuple = parsed.cast<py::tuple>();
                variables[py::str(var_repr_data)] = res_tuple[0];
                variables[py::str(var_repr_metadata)] = res_tuple[1];
            }
            catch (const py::error_already_set&)
            {
                variables[py::str(var_repr_data)] = py::dict();
                variables[py::str(var_repr_metadata)] = py::dict();
            }
        }

        py::gil_scoped_acquire acquire;
        disable_debugpy_tracing_for_current_thread();
        py::object variables = m_global_dict;
        py::object repr_data = variables[py::str(var_repr_data)];
        py::object repr_metadata = variables[py::str(var_repr_metadata)];
        nl::json body = {
            {"data", nl::json::object()},
            {"metadata", nl::json::object()}
        };
        for (const py::handle& key : repr_data)
        {
            std::string data_key = py::str(key);
            body["data"][data_key] = repr_data[key];
            if (repr_metadata.contains(key))
            {
                body["metadata"][data_key] = repr_metadata[key];
            }
        }
        PyDict_DelItem(variables.ptr(), py::str(var_repr_data).ptr());
        PyDict_DelItem(variables.ptr(), py::str(var_repr_metadata).ptr());
        reply["body"] = body;
        reply["success"] = true;
        return reply;
    }

    nl::json debugger::attach_request(const nl::json& message)
    {
        nl::json new_message = message;
        new_message["arguments"]["connect"] = {
            {"host", m_debugpy_host},
            {"port", std::stoi(m_debugpy_port)}
        };
        new_message["arguments"]["logToFile"] = true;

        // Add DebugStdLib when not just-my-code
        if (!m_just_my_code)
        {
            new_message["arguments"]["debugOptions"] = {"DebugStdLib"};
        }

        // Dynamic skip rules
        if (m_filter_internal_frames)
        {
            nl::json rules = nl::json::array();
            for (const auto& path : m_internal_modules)
            {
                rules.push_back({{"path", path}, {"include", false}});
            }
            new_message["arguments"]["rules"] = rules;
        }

        return forward_message(new_message);
    }

    nl::json debugger::configuration_done_request(const nl::json& message)
    {
        int seq = message["seq"].get<int>();
        nl::json reply = {
            {"seq", seq},
            {"type", "response"},
            {"request_seq", message["seq"]},
            {"success", true},
            {"command", message["command"]}
        };
        return reply;
    }

    nl::json debugger::copy_to_globals_request(const nl::json& message)
    {
        // This request cannot be processed if the version of debugpy is lower than 1.6.5.
        if (!m_copy_to_globals_available)
        {
            nl::json reply = {
                {"type", "response"},
                {"request_seq", message["seq"]},
                {"success", false},
                {"command", message["command"]},
                {"body", "The debugpy version must be greater than or equal 1.6.5 to allow copying a variable to the global scope."}
            };
            return reply;
        }

        std::string src_var_name = message["arguments"]["srcVariableName"].get<std::string>();
        std::string dst_var_name = message["arguments"]["dstVariableName"].get<std::string>();
        bool valid = false;
        {
            py::gil_scoped_acquire acquire;
            disable_debugpy_tracing_for_current_thread();
            py::str py_src_var_name = py::str(src_var_name);
            py::str py_dst_var_name = py::str(dst_var_name);
            bool valid_src_name = PyUnicode_IsIdentifier(py_src_var_name.ptr()) == 1;
            bool valid_dst_name = PyUnicode_IsIdentifier(py_dst_var_name.ptr()) == 1;
            valid = valid_src_name && valid_dst_name;
        }

        if (!valid)
        {
            nl::json reply = {
                {"type", "response"},
                {"request_seq", message["seq"]},
                {"success", false},
                {"command", message["command"]},
                {"message", "dstVariableName and srcVariableName must be valid identifiers"}
            };
            return reply;
        }

        // It basically runs a setExpression in the globals dictionary of Python.
        int src_frame_id = message["arguments"]["srcFrameId"].get<int>();
        int seq = message["seq"].get<int>();
        std::string expression = "globals()['" + dst_var_name + "']";
        nl::json request = {
            {"type", "request"},
            {"command", "setExpression"},
            {"seq", seq+1},
            {"arguments", {
                {"expression", expression},
                {"value", src_var_name},
                {"frameId", src_frame_id}
            }}
        };
        return forward_message(request);
    }

    nl::json debugger::variables_request_impl(const nl::json& message)
    {
        if (base_type::get_stopped_threads().empty())
        {
            py::gil_scoped_acquire acquire;
            disable_debugpy_tracing_for_current_thread();
            py::object pymessage = message;
            nl::json reply = m_pydebugger.attr("variables")(pymessage);
            return reply;
        }
        else
        {
            nl::json rep = base_type::variables_request_impl(message);
            py::gil_scoped_acquire acquire;
            disable_debugpy_tracing_for_current_thread();
            py::object pymessage = message;
            py::object pyvariables = rep["body"]["variables"];
            nl::json reply = m_pydebugger.attr("build_variables_response")(pymessage, pyvariables);
            return reply;
        }
    }

    bool debugger::start_debugpy()
    {
        // import debugpy
        std::string code = "import debugpy;";
        // specify sys.executable
        if (std::getenv("XEUS_LOG") != nullptr)
        {
            std::ofstream out("xeus.log", std::ios_base::app);
            //auto& out = std::cout;
            out << "===== DEBUGGER CONFIG =====" << std::endl;
            out << m_debugger_config.dump() << std::endl;
        }
        auto it = m_debugger_config.find("python");
        if (it != m_debugger_config.end())
        {
            code += "debugpy.configure({\'python\': r\'" + it->template get<std::string>()  + "\'});";
        }
        // call to debugpy.listen
        code += "debugpy.listen((\'" + m_debugpy_host + "\'," + m_debugpy_port + "))";
        nl::json json_code;
        json_code["code"] = code;
        nl::json rep = xdebugger::get_control_messenger().send_to_shell(json_code);
        std::string status = rep["status"].get<std::string>();
        if(status != "ok")
        {
            std::string ename = rep["ename"].get<std::string>();
            std::string evalue = rep["evalue"].get<std::string>();
            std::vector<std::string> traceback = rep["traceback"].get<std::vector<std::string>>();
            std::clog << "Exception raised when trying to import debugpy" << std::endl;
            for(std::size_t i = 0; i < traceback.size(); ++i)
            {
                std::clog << traceback[i] << std::endl;
            }
            std::clog << ename << " - " << evalue << std::endl;
        }
        else
        {
            py::gil_scoped_acquire acquire;
            disable_debugpy_tracing_for_current_thread();
            py::module xeus_python_shell = py::module::import("xeus_python_shell.debugger");
            m_pydebugger = xeus_python_shell.attr("XDebugger")();
            
            // Get debugpy version
            std::string expression = "debugpy.__version__";
            std::string version = eval(py::str(expression), m_global_dict).cast<std::string>();

            // Format the version to match [0-9]+(\s[0-9]+)*
            size_t pos = version.find_first_of("abrc");
            if (pos != std::string::npos )
            {
                version.erase(pos, version.length() - pos);
            }
            std::replace(version.begin(), version.end(), '.', ' ');

            // Check if the copy_to_globals feature is available
            m_copy_to_globals_available = !less_than_version(version, "1 6 5");
        }
        return status == "ok";
    }

    bool debugger::start()
    {
        std::string temp_dir = xeus::get_temp_directory_path();
        std::string log_dir = temp_dir + "/" + "xpython_debug_logs_" + std::to_string(xeus::get_current_pid());

        xeus::create_directory(log_dir);

        static bool debugpy_started = start_debugpy();
        if (!debugpy_started)
        {
            return false;
        }

        std::string controller_end_point = xeus::get_controller_end_point("debugger");
        std::string controller_header_end_point = xeus::get_controller_end_point("debugger_header");
        std::string publisher_end_point = xeus::get_publisher_end_point();

        bind_sockets(controller_header_end_point, controller_end_point);

        std::string debugpy_end_point = "tcp://" + m_debugpy_host + ':' + m_debugpy_port;
        m_client_runner = xeus::xthread(&xdap_tcp_client::start_debugger,
                           p_debugpy_client.get(),
                           debugpy_end_point,
                           publisher_end_point,
                           controller_end_point,
                           controller_header_end_point);

        send_recv_request("REQ");

        std::string tmp_folder = get_tmp_prefix();
        xeus::create_directory(tmp_folder);

        return true;
    }

    void debugger::stop()
    {
        std::string controller_end_point = xeus::get_controller_end_point("debugger");
        std::string controller_header_end_point = xeus::get_controller_end_point("debugger_header");
        unbind_sockets(controller_header_end_point, controller_end_point);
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

    std::unique_ptr<xeus::xdebugger> make_python_debugger(
                                                         py::dict globals,   
                                                          xeus::xcontext& context,
                                                          const xeus::xkernel_configuration& config,
                                                          const std::string& user_name,
                                                          const std::string& session_id,
                                                          const nl::json& debugger_config)
    {
        return std::unique_ptr<xeus::xdebugger>(new debugger(globals,context,
                                                             config, user_name, session_id, debugger_config));
    }

    nl::json debugger::modules(const nl::json& message)
    {
        py::gil_scoped_acquire acquire;
        disable_debugpy_tracing_for_current_thread();
        py::module sys = py::module::import("sys");
        py::list modules = sys.attr("modules").attr("values")();

        int start_module = message.value("startModule", 0);
        int module_count = message.value("moduleCount", static_cast<int>(py::len(modules)));

        nl::json mods = nl::json::array();
        for (int i = start_module; i < module_count && i < static_cast<int>(py::len(modules)); ++i)
        {
            py::object module = modules[i];
            py::object spec = getattr(module, "__spec__", py::none());
            py::object origin = py::none();
            if (!spec.is_none())
                origin = getattr(spec, "origin", py::none());

            if (!origin.is_none())
            {
                std::string filename = py::str(origin);
                if (filename.size() > 3 && filename.substr(filename.size() - 3) == ".py")
                {
                    mods.push_back({
                        {"id", i},
                        {"name", py::str(module.attr("__name__"))},
                        {"path", filename}
                    });
                }
            }
        }

        return {
            {"body", {
                {"modules", mods},
                {"totalModules", py::len(modules)}
            }}
        };
    }
}
