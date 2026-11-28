# css - VS Code tasks usage

_Created: 29 Oct 2026 · Created By: USW_

How to use the VS Code tasks of the css devcontainer, what each one is for, and how to run the tests and the bench tester.

All paths in this document are relative to the css repository root.

Source files: `.vscode/tasks.json`, `.vscode/launch.json`, `.vscode/settings.json`, `.devcontainer/devcontainer.json`, `tests/run_tests.sh`, `tools/css_tester/selftest.sh`.

---

## 1. Before you start

1. Open the `css` folder in VS Code.
2. **Reopen in Container** (`.devcontainer/devcontainer.json`). All tasks run in the container shell (bash, Linux). They will not run on the Windows host.
3. The container sets the environment automatically:

| Variable | Value | Meaning |
|---|---|---|
| `XL300_DOMAIN_ID` | `90` | Bench domain for the tasks and the tester. The self test sets `118` itself. Never the vehicle domain 10. |
| `XL300_ROLE_SOURCE` | `fixed_active` | No node agent on the bench; css behaves as ACTIVE. |
| `CSS_CONFIG` | `config/css.json` | Config used when css starts without an argument. |
| `XL300_QOS_FILE` | set by SDK image | Contract QoS profiles. |

To run a task: **Ctrl+Shift+P** -> `Tasks: Run Task` -> pick the label. The default build is **Ctrl+Shift+B**.

## 2. The tasks

| Label | What it runs | Use it for |
|---|---|---|
| `Build` | CMake configure into `build/` (Debug, Ninja, compile commands) and build | Default build, Ctrl+Shift+B |
| `Clean` | removes `build/` | Start again from nothing |
| `Clean and Build` | `Clean`, then `Build` | After a CMake change |
| `Unit tests (css_core_test scenarios, css_mav_test MAVLink link, css_io_test mapping)` | `./build/css_core_test` and `./build/css_io_test` | Quick check of the decision logic and the mapping, no bus. Depends on `Build`. |
| `Run css` | `./build/css config/css.json` | Run the supervisor on the bench domain. Stop with Ctrl+C. Depends on `Build`. |
| `Run css_tester page (css runs elsewhere, e.g. the Run css task; http://localhost:8098)` | `server.py` with the tester on port 8098 | Browser page to play the TMS, the Platform Controller, the SES and the navigation, and to control the simulated channels and ROC, against a running css. Depends on `Build`. |
| `Self test (css + css_tester, scripted session on domain 118, about 3 min)` | `tools/css_tester/selftest.sh` | Closed loop over the bus: css and the tester in one container, a scripted session with checks on the state lines. Depends on `Build`. |
| `Container tests (core, mapping)` | `tests/run_tests.sh` with `OUT` set to `tests/results` | The automated run of both unit suites. |

### What Container tests runs (in order)

1. Configure and build the Release configuration into `/tmp/ses_build`. The build log goes to `OUT/build.log`.
2. `css_core_test`: scenarios of the decision logic (TC-CSS-C-nn), log to `OUT/css_core_test.log`.
3. `css_io_test`: configuration and contract mapping (TC-CSS-M-nn), log to `OUT/css_io_test.log`.

The command prints `css tests: failures=N` and exits with N. A zero exit code means every check passed.

### What the self test checks

`tools/css_tester/selftest.sh` starts `css` and `css_tester` on domain 118 and drives the phases A to J (nominal, acknowledged message, uplink, SATCOM down, ROC silent into LOC-T1, T2, T3 and the SES override, recovery under the override, restart with the latch restored, release). Each phase is checked on the state lines the tester prints. The expected results are in [TEST_CASES.md](TEST_CASES.md), section 3.

## 3. Debugging (F5)

Two launch configurations are in `.vscode/launch.json`:

| Configuration | Program | Notes |
|---|---|---|
| `Debug css` | `build/css` with `config/css.json` | Runs the `Build` task first |
| `Debug css_core_test` | `build/css_core_test` | Runs the `Build` task first; step through a scenario |

## 4. Parallel use for bench testing

The bench tester (section 5) plays the navigation and the subsystems. Do not run it on the same domain as another source of the same topics: one stimulus source per topic.

- One css per domain. The tester plays the rest of the vehicle.
- Use the `Run css` task with the tester page, not with the self test (the self test uses domain 118).

## 5. Browser bench tester (not a VS Code task)

The tester page is started from the `Run css_tester page` task, or from the Windows host with the launcher:

```powershell
powershell -ExecutionPolicy Bypass -File tools\css_tester\run_tester.ps1           # css + tester in one container
powershell -ExecutionPolicy Bypass -File tools\css_tester\run_tester.ps1 -NoCss    # css runs elsewhere on the same domain
```

Open http://localhost:8098. The help page is `tools/css_tester/public/guide.html` (the Help button of the page). The protocol is in `tools/css_tester/README.md`.

## 6. Quick recipes

| Want | Do |
|---|---|
| Check the logic after an edit | `Build`, then `Unit tests` |
| Full automated run, for the record | `Container tests`; copy `tests/results/` into the test record |
| Closed loop over the bus | `Self test` (about 3 minutes) |
| Watch css decide | `Run css` in one terminal, and the tester page with `run_tester.ps1 -NoCss` (css runs elsewhere, same domain) |
| Step through a scenario | `Debug css_core_test` |
| Regenerate the test case reference | run `make_test_cases.py --repo .` (xl300-common tools; in the SDK image `$XL300_COMMON_TOOLS`), driven by `tests/test_cases.json` after a new run (container tests and self test); output is `docs/TEST_CASES.md` |

## 7. Known issues in the current setup

- The self test is not part of `Container tests`: it needs the bus (host networking) and takes about 3 minutes.
- The stored results in `tests/results/` are from the container run of 28 November 2026 on SDK 3.12.0-1 (the pymavlink check of `tools/mavlink_golden` from 11 November 2026 on 3.10.1-1). Run `Container tests` and `Self test` again before a test record is written.
