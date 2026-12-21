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

1. Configure and build the library:

   ```bash
   cmake -B build -DPKE_ECS_BUILD_TESTS=ON
   cmake --build build --config Debug
   ```

   `PKE_ECS_BUILD_TESTS` defaults to `OFF`. The `tests/` directory is currently a
   placeholder, so no test targets are registered yet; when adding tests, provide
   a `tests/CMakeLists.txt` that registers them with CTest.

2. Run the test suite:

   ```bash
   ctest --test-dir build --output-on-failure
   ```

3. If you enable tests, ensure they all pass before committing.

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
