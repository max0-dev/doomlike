# CLAUDE.md

C++20 project: CMake with the Visual Studio 2026 generator (multi-config), MSVC, dependencies through vcpkg (manifest `vcpkg.json`, submodule `vcpkg/`). Windows only. Edited in VS Code with clangd, or in Visual Studio through `build/vs2026/doomlike.slnx`.

## Project map
- `core/src` (+ `core/src/include/doomlike`): library with the logic. Public headers in `src/include/doomlike/`, sources in `src/`, in matching folders.
- `editor/src`: the executable, kept thin.
- `tests/src`: Catch2 v3 tests, its own target linking `core`. Never add tests to `core` or `editor`.
- `cmake/ProjectOptions.cmake`: `project_setup_target()` adds warnings, sanitizers, Solution Explorer folders and the clangd database entry. Call it on every new target.
- `cmake/ClangdDatabase.cmake`: writes `build/vs2026/clangd/<Config>/compile_commands.json` on every configure (the VS generator doesn't); `.clangd` reads the Debug one.
- `res/`: runtime assets. GLSL shaders (`.vert`, `.frag`, ...) are checked with glslangValidator (vcpkg `glslang[tools]`) during the build by the `shaders` target (`cmake/Shaders.cmake`), so a shader error fails the build. Then the `copy_res` target copies `res/` to `out/<Config>/res`, next to the editor, which loads files with paths like `res/core/object_lit.vert` (VS runs it from `out/<Config>/`).
- Never edit `build/`, `out/`, or `vcpkg/`.

## Build / test
- `cmake --preset vs2026` configures once for all configs (solution + clangd database).
- `cmake --build --preset debug|release|relwithdebinfo`, `ctest --preset debug|release|relwithdebinfo`.
- `cmake --workflow --preset debug|release` runs configure, build and test.
- Programs go to `out/<Config>/`.
- Smart App Control on this machine may block a freshly built `out/Debug/tests.exe` ("blocked by your organization's Device Guard policy"); use the `release` presets to run tests when that happens.
- Sources are globbed (`CONFIGURE_DEPENDS`), so new files need no CMake edits.

## Conventions
- Member variables are `mVariable`; types and methods are PascalCase.
- Format with `.clang-format`; clang-tidy checks are in `.clang-tidy`.
- `/cr [target]` reviews recent code for bugs and architecture and adds Catch2 tests (`.claude/skills/cr`).
- Commits are small and focused, with lowercase descriptive messages. Commit only when asked.
