"""Executed by test_wasm_webgl.html through a real kernel execute_request."""


def check_webgl(enabled):
    import pyjs

    # Verify Python can read a file created through the kernel's JavaScript FS export.
    with open("/webgl-smoke.txt", encoding="utf-8") as source:
        assert source.read() == "runtime exports preserved"

    runtime = pyjs.pyjs_core._module
    if not enabled:
        assert getattr(runtime, "GL", None) is None
        print("PASS Python WebGL disabled", flush=True)
        return

    canvas = pyjs.js.OffscreenCanvas.new(2, 2)
    runtime.GL.offscreenCanvases.python_webgl_smoke = canvas
    options = pyjs.js.Object.new()
    options.majorVersion = 2
    options.minorVersion = 0
    context = runtime.GL.createContext(canvas, options)
    assert pyjs.to_py(context) > 0, "WebGL2 context creation failed"
    try:
        assert pyjs.to_py(runtime.GL.makeContextCurrent(context))
        gl = runtime.GL.currentContext.GLctx
        assert pyjs.to_py(gl.getParameter(gl.VERSION)).startswith("WebGL 2")
        gl.clearColor(1, 0, 0, 1)
        gl.clear(gl.COLOR_BUFFER_BIT)
        pixel = pyjs.js.Uint8Array.new(4)
        gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, pixel)
        actual = bytes(pyjs.to_py(pixel))
        assert actual == bytes([255, 0, 0, 255]), actual
    finally:
        runtime.GL.deleteContext(context)
        del runtime.GL.offscreenCanvases.python_webgl_smoke

    print("PASS Python WebGL enabled", flush=True)
