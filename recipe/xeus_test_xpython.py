import math
import platform
import sys

import pytest


def test_ipython_shell():
    from IPython import get_ipython
    from IPython.display import display

    assert get_ipython() is not None, "get_ipython() returned None"
    display("hello from xeus-python")


def test_platform():
    print(sys.version)
    print(platform.platform())

    assert sys.platform == "emscripten"
    assert platform.system() == "Emscripten"


def test_machine():
    machine = platform.machine()
    assert machine in ("wasm32", "wasm64")

    expected_maxsize = 2**31 - 1 if machine == "wasm32" else 2**63 - 1
    assert sys.maxsize == expected_maxsize


def test_math():
    assert math.sqrt(2) == pytest.approx(1.4142135623730950, abs=1e-12)


def test_text_file(tmp_path):
    path = tmp_path / "test.txt"
    text = "Hello from xeus-python\nSecond line with unicode: éèê\n"
    path.write_text(text, encoding="utf-8")
    assert path.read_text(encoding="utf-8") == text


def test_pyjs_core_is_builtin():
    # pyjs >= 6: the core module is part of the kernel binary
    assert "pyjs_core" in sys.builtin_module_names


def test_pyjs_calls_javascript():
    import pyjs

    assert pyjs.js.Math.sqrt(16) == 4
    assert pyjs.js.JSON.parse('{"a": [1, 2]}').to_py() == {"a": [1, 2]}


def test_pyjs_javascript_calls_python():
    import pyjs

    add_one = pyjs.js.Function("f", "x", "return f(x) + 1")
    assert add_one(lambda x: 2 * x, 20) == 41


def test_pyjs_javascript_error():
    import pyjs

    throw = pyjs.js.Function("throw new TypeError('from js')")
    with pytest.raises(pyjs.JSException, match="from js"):
        throw()


def test_js_module():
    # the PEP 818 / pyodide names
    import js
    from pyodide.ffi import create_proxy

    proxy = create_proxy(lambda: 42)
    assert js.Function("f", "return f()")(proxy) == 42
    proxy.destroy()
