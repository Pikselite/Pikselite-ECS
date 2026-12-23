# Contributing to Pikselite-ECS

Welcome to the Pikselite-ECS repository! Thanks for wanting to contribute. This
guide will help you get started.

## Setup

1. Install the prerequisites:
   - [CMake](https://cmake.org/download/) **3.21** or newer.
   - A **C++17** compiler (MSVC 2019+, GCC 9+, or Clang 10+).
   - [Git](https://git-scm.com/downloads).
2. Clone the repository:

   ```bash
   git clone https://github.com/Pikselite/Pikselite-ECS.git
   cd Pikselite-ECS
   ```

No dependency setup script is required: `pke-ecs` has no external dependencies.

## Build and Test

1. Configure and build with tests enabled:

   ```bash
   cmake -B build -DPKE_ECS_BUILD_TESTS=ON
   cmake --build build --config Debug
   ```

   `PKE_ECS_BUILD_TESTS` defaults to `OFF`. Enabling it builds `pke_ecs_tests`
   from `tests/` (GoogleTest + CTest). The first configure needs network access
   to fetch GoogleTest; afterwards it is cached in `build/_deps/`.

2. Run the test suite:

   ```bash
   ctest --test-dir build -C Debug --output-on-failure
   ```

   On a single-config generator (Makefiles, Ninja), drop `--config Debug` and
   `-C Debug`.

3. Add or update tests with any behavior change and make sure the whole suite
   passes before committing (in Debug and, when relevant, Release). See
   [`docs/testing.md`](./docs/testing.md) for where tests live, how they are
   named, when to write them, and the full testing workflow.

## Making Changes

1. Create a new branch from `dev`:

   ```bash
   git checkout -b feature/your-feature-name
   ```

2. Make your changes following the project's coding conventions (below).
3. Commit your changes with a descriptive message (see commit guidelines below).

## Development Conventions

- Code naming: `camelCase` for variables and functions, `PascalCase` for types.
- File naming: `PascalCase`.
- Folder naming: `camelCase`.
- Language level: C++17.
- Test files: `PascalCaseTests.cpp` in `tests/`, with `<TypeOrFeature>Tests`
  suites and behavior-statement test names; see
  [`docs/testing.md`](./docs/testing.md).
- Match the formatting and style of the surrounding code.

## Commit Guidelines

- Keep commits focused on a single change.
- Use a descriptive subject line, optionally prefixed like `[ADD]`, `[UPD]`, or
  `[FIX]` as in the existing history.
- Explain the *why* in the body when the change is not obvious.

## Pull Request

1. Push your branch to your fork.
2. Open a Pull Request against the `dev` branch.
3. Fill in the PR template, describing what you changed and why.

## Reporting Bugs / Suggesting Improvements

- Open an issue on the tracker.
- Provide a clear title, reproduction steps (if applicable), and your environment
  details (OS, compiler, CMake version).

---

Thank you for contributing!
