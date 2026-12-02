# Contributing to Xeus-python

Xeus and xeus-python are subprojects of Project Jupyter and subject to the [Jupyter governance](https://github.com/jupyter/governance) and [Code of conduct](https://github.com/jupyter/governance/blob/master/conduct/code_of_conduct.md).

## General Guidelines

For general documentation about contributing to Jupyter projects, see the [Project Jupyter Contributor Documentation](https://jupyter.readthedocs.io/en/latest/contributor/content-contributor.html).

## Community

The Xeus team organizes public video meetings. The schedule for future meetings and minutes of past meetings can be found on our [team compass](https://jupyter-xeus.github.io/).

## Setting up a development environment

First, you need to fork the project and clone it:

```bash
git clone https://github.com/<your-github-username>/xeus-python.git
```

The development environment (compiler, cmake, dependencies) is managed by [pixi](https://pixi.sh), the tasks are defined in `pixi.toml`.

## Building and installing xeus-python

```bash
# configure, build and install into the pixi environment
pixi run install          # or `pixi run install static`
```

## Running the tests

```bash
pixi run test-cpp         # the C++ test suite (debugger)
pixi run test-python      # the kernel tests
pixi run test             # both
```

## The WebAssembly kernel

The kernel for [JupyterLite](https://github.com/jupyterlite/xeus) is built as a conda package (`recipe/`) against [emscripten-forge](https://repo.prefix.dev/emscripten-forge/6x) and tested with [xeus-tester](https://github.com/emscripten-forge/recipes/tree/emscripten-6x/recipes/recipes_native/xeus-tester) in node and in a headless browser:

```bash
pixi run -e wasm build-wasm32    # or build-wasm64
pixi run -e lite lite-serve      # a JupyterLite site with that wasm32 kernel
```

## Debugging the debugger

You can redirect all debugpy logs to a logs directory with:

```bash
export DEBUGPY_LOG_DIR=/home/path/to/logs
```

You can also enable xeus logging with:

```bash
export XEUS_LOG=1
```
