# run as one notebook cell: top-level await, on a JavaScript promise too
import asyncio

import pyjs

await asyncio.sleep(0.01)

resolved = pyjs.js.Function("return new Promise(resolve => setTimeout(() => resolve(42), 10))")
assert await resolved() == 42

# JSPI: only where the JavaScript engine has it
if pyjs.can_run_sync():
    assert pyjs.run_sync(resolved()) == 42

print("cell done")
