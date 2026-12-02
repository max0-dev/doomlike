---
name: cr
description: Code review + test for recently written code in doomlike. Builds the project in a background agent while reviewing the target code for bugs and judging its architecture, then writes Catch2 tests for the behaviour and the bugs found where testing is worthwhile. Use when the user runs /cr [feature or files], or asks to "review and test" part of the project.
argument-hint: "[feature, file paths or commit range; empty = recent changes]"
---

# /cr: review, judge, build and test

Target: `$ARGUMENTS`.
- Empty: the recently written code. Use the uncommitted changes (`git status`, `git diff HEAD`, plus untracked files). If the tree is clean, use the last commit (`git show HEAD`).
- A commit range (e.g. `HEAD~3..`): the files changed in it.
- A feature name or paths: find the matching files under `core/src`, `editor/src`, `tests/src`.

Review the whole of each target file, not only the changed lines, but report findings in the changed code first.

Follow these steps in order. Steps 1 and 2 run at the same time.

## 1. Start the build in the background (first tool call)

Spawn one background agent (`Agent` tool, `subagent_type: general-purpose`, `run_in_background: true`) with this task, report-only:

> In <repo root>, do NOT edit, create or delete files. Run `cmake --preset vs2026`, then
> `cmake --build --preset debug --clean-first 2>&1`. If it builds, run
> `ctest --preset debug 2>&1`. If ctest reports that `tests.exe` could not be listed or run and
> running `out\Debug\tests.exe` directly says it "was blocked by your organization's Device Guard
> policy" (Windows Smart App Control), build and test the `release` presets instead and say so.
> Report: build success/failure; every compiler error and warning in project files (ignore
> vcpkg/ and build/), deduplicated and verbatim with file(line) and the warning number (Cxxxx),
> calling out the target files <list them>; linker errors verbatim; test pass/fail counts and the
> full output of failing tests, including ASan reports. Facts only, no fixes.

Don't edit any source file while that agent is running: a half-written file would break its build. Writing outside the source tree is fine.

## 2. Review the code while it builds

Read the target files fully, plus what they depend on and what calls them (`Grep` for their types and functions). For third-party APIs, read the headers in `build/vs2026/vcpkg_installed/x64-windows/include/` rather than relying on memory.

### Bugs, roughly in this order
- **Lifetime/ownership:** dangling references/pointers/`string_view`s/spans to locals or temporaries, use-after-move, use-after-free, iterator invalidation, copy/move of RAII wrappers that own a handle (missing rule of 0/5).
- **Out-of-bounds/UB:** unchecked indices, assumptions about input sizes, uninitialised members, integer overflow, signed/unsigned mixing, narrowing, division by zero, float equality.
- **Logic:** off-by-one, wrong condition or operator, inverted checks, missed cases in `switch`, state not reset, order-of-operations mistakes, frame-time/units mix-ups.
- **Error handling:** silent failures, errors logged without the path/reason, no way for the caller to tell success from failure, half-built objects returned on error.
- **Dead or unfinished code:** functions never called, members never read, results discarded, TODOs on paths that run.
- **Concurrency** (if any threads): data races, missing synchronisation, lock order.

Verify every finding against the code before reporting it: trace the path that triggers it. Drop anything you can't make concrete.

### Architecture judgment
Give a short verdict (good / acceptable / needs rework) with reasons, judging:
- **Placement:** logic lives in `core` (testable), `editor` stays thin; nothing in `core` depends on `editor` or `tests`.
- **Responsibilities:** each class/function does one thing; no god objects; no hidden global state or singletons that make testing hard.
- **Interfaces:** public headers in `core/src/include/doomlike/` expose only what callers need; third-party types don't leak into them without reason; single-arg constructors are `explicit`; `const`/`[[nodiscard]]`/ownership in signatures are right (`std::unique_ptr` for ownership, references/`std::span` for borrowing).
- **Dependencies:** direction makes sense, no cycles between headers/modules, includes are minimal.
- **Testability:** can the behaviour be observed and driven from a test without a window/GPU/files? If not, what is the smallest seam that would allow it.
- **Fit with the rest of the code:** consistent with existing patterns and the conventions in CLAUDE.md, or a justified departure.

Point out over-engineering as well as under-engineering. Name concrete changes, not general advice.

## 3. Merge in the build results

When the build agent's notification arrives, add its errors/warnings for the target files to the findings. If the build fails in the target files, that's the top finding.

## 4. Write Catch2 tests (when needed)

Write tests when the target has behaviour that can be checked: logic in `core`, or a confirmed bug. Skip them, and say why in the report, for pure declarations, trivial glue, `editor` code with nothing to assert, or code already covered by existing tests (check `tests/src` first).

- Put them in `tests/src/<area>_test.cpp` (snake_case). Never in `core` or `editor`. The tests glob picks up new files; no CMake edits.
- Make fixtures in the test itself: small files in `std::filesystem::temp_directory_path()` with a `doomlike_` prefix (delete them at the end), or objects built in memory. Don't add binary assets to the repo for tests.
- Tag tests `[area][subarea]` and give them names that say what should happen.
- Cover the normal path, the edge cases, and **one test per confirmed bug that asserts the correct behaviour**, so it fails now and passes once the bug is fixed. Note in a comment which finding it covers.
- If the code has no way to observe its result, add the smallest read-only accessor needed (e.g. a `const&` getter) and say so in the report. Don't change behaviour or fix bugs unless the user asked for that.
- `catch_discover_tests` runs one process per test case, so a test that crashes or trips ASan only fails its own ctest entry.

Then build and run only the new tests: `cmake --build --preset debug && ctest --preset debug -R "<tag or name>"` (or the `release` presets if Smart App Control blocks the Debug `tests.exe`, as in step 1). Run `clang-format -i` on new and edited files if clang-format is on PATH.

## 5. Report

Keep it short:
1. **Build:** result, which config was tested, and warnings in the target files.
2. **Findings:** ranked most severe first, each with `file:line`, what goes wrong and when, and the fix in one line.
3. **Architecture:** the verdict and the concrete changes worth making, most valuable first.
4. **Tests:** file, what each test covers, which pass and which fail (and which finding each failure points to), or why no tests were written.
5. Ask whether to fix the findings. Don't fix them unprompted.
