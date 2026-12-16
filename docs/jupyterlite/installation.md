(installation)=

# Installation

## Deprecation notice

The `jupyterlite-xeus-python` package is deprecated and has been superseded by the [`jupyterlite-xeus`](https://github.com/jupyterlite/xeus) project.

The installation instructions previously documented on this page apply to the deprecated package and should not be used for new installations.

For current installation instructions and setup information, please refer to the [jupyterlite-xeus documentation](https://github.com/jupyterlite/xeus).


You can install `jupyterlite-xeus-python` with conda/mamba

```
mamba install -c conda-forge jupyterlite-xeus-python
```

Or with `pip`:

```
pip install jupyterlite-xeus-python
```

Once you have installed `jupyterlite-xeus-python`, you can use it as a kernel in JupyterLite. You can use the `jupyter lite` command line interface to build a JupyterLite application to start using the `xeus-python` kernel:

```bash
jupyter lite build
```
