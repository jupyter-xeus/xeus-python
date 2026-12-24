# Changelog

## 1.0.0 (2026-12-24)

### Breaking changes

- The debugger now relies on swatter instead of debugpy ([#726](https://github.com/jupyter-xeus/xeus-python/pull/726))
- The wasm kernel now requires pyjs >= 7 ([#721](https://github.com/jupyter-xeus/xeus-python/pull/721))

### Changes

- Keep xpython kernel lifecycle messages off stdout ([#722](https://github.com/jupyter-xeus/xeus-python/pull/722))
- pyjs >= 7, wasm tests with xeus-tester ([#721](https://github.com/jupyter-xeus/xeus-python/pull/721))
- DOC: Update outdated JupyterLite documentation ([#728](https://github.com/jupyter-xeus/xeus-python/pull/728))
- Add CHANGELOG.md backfilled from 0.15.12 to 0.19.2 ([#729](https://github.com/jupyter-xeus/xeus-python/pull/729))
- Switched from debugpy to swatter and added the debugger to the wasm kernel ([#726](https://github.com/jupyter-xeus/xeus-python/pull/726))
- Add WebGL support for the Wasm kernel ([#724](https://github.com/jupyter-xeus/xeus-python/pull/724))
- raw: avoid IndexError on empty or comment-only cells ([#720](https://github.com/jupyter-xeus/xeus-python/pull/720))
- debugger: use ast.literal_eval in richInspectVariables ([#719](https://github.com/jupyter-xeus/xeus-python/pull/719))

## 0.19.2 (2026-11-24)

- Removed loop on tests ([#717](https://github.com/jupyter-xeus/xeus-python/pull/717))
- error handling fix ([#713](https://github.com/jupyter-xeus/xeus-python/pull/713))
- Made debugger available on raw interpreter, all python versions ([#716](https://github.com/jupyter-xeus/xeus-python/pull/716))
- Fixed deadlock in debugger ([#715](https://github.com/jupyter-xeus/xeus-python/pull/715))

## 0.19.1 (2026-09-21)

- 6x compatible changes ([#711](https://github.com/jupyter-xeus/xeus-python/pull/711))
- Removed upper bound on python in environemnt-dev.yml ([#710](https://github.com/jupyter-xeus/xeus-python/pull/710))
- Checks srcVariableName and dstVariableName in copy_to_global_request ([#709](https://github.com/jupyter-xeus/xeus-python/pull/709))
- bump versions ([#707](https://github.com/jupyter-xeus/xeus-python/pull/707))

## 0.19.0 (2026-04-15)

- Update xeus version constraint in YAML file, trigger rebuild of lite deployment ([#705](https://github.com/jupyter-xeus/xeus-python/pull/705))
- fix input ([#704](https://github.com/jupyter-xeus/xeus-python/pull/704))
- async-kernel ([#697](https://github.com/jupyter-xeus/xeus-python/pull/697))

## 0.18.3 (2026-03-30)

- Removed unused headers ([#703](https://github.com/jupyter-xeus/xeus-python/pull/703))
- Fixes various problems revealed by Windows CI runs ([#702](https://github.com/jupyter-xeus/xeus-python/pull/702))
- Simplified comm lifetime management ([#701](https://github.com/jupyter-xeus/xeus-python/pull/701))
- Stores comms created by create_comm in a map ([#700](https://github.com/jupyter-xeus/xeus-python/pull/700))
- Added sanitizer ([#699](https://github.com/jupyter-xeus/xeus-python/pull/699))

## 0.18.2 (2026-03-23)

- Creates and register the comm target when it does not exist ([#698](https://github.com/jupyter-xeus/xeus-python/pull/698))
- Updated dependencies in README

## 0.18.1 (2026-03-08)

- Use an integer rather than a string for the codemirror mode version ([#696](https://github.com/jupyter-xeus/xeus-python/pull/696))
- Updated dependencies versions in CMakeLists.txt ([#695](https://github.com/jupyter-xeus/xeus-python/pull/695))

## 0.18.0 (2026-03-05)

- pass supported features ([#694](https://github.com/jupyter-xeus/xeus-python/pull/694))
- Upgrade ([#693](https://github.com/jupyter-xeus/xeus-python/pull/693))

## 0.17.8 (2026-02-23)

- hotfix to unbreak syntax highlighting ([#692](https://github.com/jupyter-xeus/xeus-python/pull/692))

## 0.17.7 (2026-02-18)

- Added supported_features in kernel_info_reply ([#690](https://github.com/jupyter-xeus/xeus-python/pull/690))
- Stop mentioning beta.mamba.pm ([#688](https://github.com/jupyter-xeus/xeus-python/pull/688))
- Fix lite deployment ([#680](https://github.com/jupyter-xeus/xeus-python/pull/680))
- Use xeus's routines for creating the replies ([#675](https://github.com/jupyter-xeus/xeus-python/pull/675))
- Update zulip link to point to kernels channel
- Add Modules Request to the debugger protocol ([#674](https://github.com/jupyter-xeus/xeus-python/pull/674))

## 0.17.6 (2025-09-26)

- Require jupyterlite 0.6 ([#670](https://github.com/jupyter-xeus/xeus-python/pull/670))
- Add everything in notebooks dir ([#669](https://github.com/jupyter-xeus/xeus-python/pull/669))
- Add JupyterLite deployment ([#668](https://github.com/jupyter-xeus/xeus-python/pull/668))
- Fix typo ([#667](https://github.com/jupyter-xeus/xeus-python/pull/667))

## 0.17.5 (2025-09-19)

- Added debugger tests back ([#666](https://github.com/jupyter-xeus/xeus-python/pull/666))
- Added Pyton 3.13 upper bound in environment-dev file ([#664](https://github.com/jupyter-xeus/xeus-python/pull/664))
- Fixed undefined behavior of detached thread ([#663](https://github.com/jupyter-xeus/xeus-python/pull/663))
- Fixed silent mode in raw interpreter ([#659](https://github.com/jupyter-xeus/xeus-python/pull/659))
- Upgraded nlohamnn_json version ([#662](https://github.com/jupyter-xeus/xeus-python/pull/662))
- Ci fix ([#660](https://github.com/jupyter-xeus/xeus-python/pull/660))
- Switch to a shared xeus for the emscripten build ([#657](https://github.com/jupyter-xeus/xeus-python/pull/657))
- Link to the Jupyter Zulip ([#656](https://github.com/jupyter-xeus/xeus-python/pull/656))

## 0.17.4 (2025-04-10)

- Missing libs for Python 3.13 with WASM ([#655](https://github.com/jupyter-xeus/xeus-python/pull/655))

## 0.17.3 (2025-04-10)

- Fix deprecation on GetPythonHome ([#652](https://github.com/jupyter-xeus/xeus-python/pull/652))
- Fix IPython 9 ([#654](https://github.com/jupyter-xeus/xeus-python/pull/654))
- Properly extract Python error when executing code with IPython ([#653](https://github.com/jupyter-xeus/xeus-python/pull/653))
- Pin IPython to <9, cmake<4, and miromamba==2.0.5
- Fix kernel logo to be the same as JupyterLab logo for Python files
- Update jupyter_kernel_test to 0.7
- Upgraded to setup-micromamba 2
- Update README.md
- Cleanup the post.js ([#644](https://github.com/jupyter-xeus/xeus-python/pull/644))
- Update docs build ([#642](https://github.com/jupyter-xeus/xeus-python/pull/642))

## 0.17.2 (2024-10-23)

- Add `zstd` for wasm build ([#641](https://github.com/jupyter-xeus/xeus-python/pull/641))

## 0.17.1 (2024-07-12)

- Attempt to use xclient_zmq for the debugger_client ([#627](https://github.com/jupyter-xeus/xeus-python/pull/627))
- Refactoring some utilities ([#636](https://github.com/jupyter-xeus/xeus-python/pull/636))
- Update required xeus & xeus-zmq versions ([#634](https://github.com/jupyter-xeus/xeus-python/pull/634))
- Fix for debugger::stop function ([#633](https://github.com/jupyter-xeus/xeus-python/pull/633))
- Update deprecated functions ([#629](https://github.com/jupyter-xeus/xeus-python/pull/629))
- Removing dependency on cppzmq ([#631](https://github.com/jupyter-xeus/xeus-python/pull/631))
- Fixed the debugger not starting ([#632](https://github.com/jupyter-xeus/xeus-python/pull/632))
- Update CI ([#630](https://github.com/jupyter-xeus/xeus-python/pull/630))

## 0.17.0 (2024-06-03)

- Upgraded to xeus-python-shell 0.6.3 ([#626](https://github.com/jupyter-xeus/xeus-python/pull/626))
- Upgrade xeus5 ([#624](https://github.com/jupyter-xeus/xeus-python/pull/624))
- Minor fixes ([#618](https://github.com/jupyter-xeus/xeus-python/pull/618))

## 0.16.0 (2024-03-13)

- use pyjs 2.0.0  ([#617](https://github.com/jupyter-xeus/xeus-python/pull/617))
- Update CI ([#606](https://github.com/jupyter-xeus/xeus-python/pull/606))
- update jupyter lite link ([#616](https://github.com/jupyter-xeus/xeus-python/pull/616))
- Install `jupyterlite-xeus` from conda-forge ([#614](https://github.com/jupyter-xeus/xeus-python/pull/614))
- Upgraded to xeus-zmq 1.3.0 and built with cpp17
- Update links ([#612](https://github.com/jupyter-xeus/xeus-python/pull/612))
- Fix link to icon ([#611](https://github.com/jupyter-xeus/xeus-python/pull/611))
- Update docs showcasing jupyterlite xeus-python ([#607](https://github.com/jupyter-xeus/xeus-python/pull/607))
- catch cpp exceptions ([#610](https://github.com/jupyter-xeus/xeus-python/pull/610))

## 0.15.13 (2024-01-11)

- fix wrong python version in kernelspec ([#609](https://github.com/jupyter-xeus/xeus-python/pull/609))
- Update xeus-zmq required version
- Add the copy-to-globals flag in debug_info response
- Fix readthedocs config file name ([#608](https://github.com/jupyter-xeus/xeus-python/pull/608))

## 0.15.12 (2023-12-07)

- make wasm build more consistent ([#605](https://github.com/jupyter-xeus/xeus-python/pull/605))
