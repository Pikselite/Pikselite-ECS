# Writing and Running Tests

This guide explains how tests are organised in `pke-ecs`, how to build and run
them, and the conventions to follow when adding new ones. The suite uses
[GoogleTest](https://github.com/google/googletest) and is registered with CTest.

The short version:

```bash
cmake -S . -B build -DPKE_ECS_BUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

On a single-config generator (Makefiles, Ninja) drop `--config Debug` and
`-C Debug`.

## At a glance

- **Where tests live:** in `tests/`, one `<Area>Tests.cpp` file per area of
  behavior. `tests/CMakeLists.txt` builds them into the `pke_ecs_tests` target
  and registers each test with CTest; register any new file in
  `add_executable(pke_ecs_tests ...)`.
- **How you name them:** files use `PascalCaseTests.cpp`, suites use
  `<TypeOrFeature>Tests`, and test names are behavior statements (e.g.
  `InsertRejectsDuplicates`, not `TestInsert2`). A failing name should read like
  a bug report. See [4.2 Naming](#42-naming) for details.
- **When you write them:** whenever you change behavior — add tests for new
  features, add a regression test alongside every bug fix, and update existing
  tests when behavior intentionally changes. Rebuild and run the suite (in
  Debug, and in Release when relevant) before committing or opening a PR.

---

## 1. Prerequisites

- **CMake 3.21 or newer**.
- A **C++17** compiler: MSVC 2019+, GCC 9+, or Clang 10+.
- **Git** and a network connection for the *first* configure, because GoogleTest
  is fetched on demand with `FetchContent`. After the first configure it is
  cached in `build/_deps/` and no network access is needed.

No other dependency has to be installed manually: `pke_ecs` itself is
dependency-free.

---

## 2. Layout

```text
tests/
├── CMakeLists.txt          # test target + GoogleTest dependency
├── EntityManagerTests.cpp  # EntityManager behaviour
├── EntitySetTests.cpp      # EntitySet invariants
├── ComponentArrayTests.cpp # dense component storage
└── EcsIntegrationTests.cpp # ComponentManager / SystemManager / whole-world flow
```

`tests/CMakeLists.txt`:

```cmake
include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.2
  GIT_SHALLOW TRUE
)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
if(MSVC)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif()

FetchContent_MakeAvailable(googletest)

add_executable(pke_ecs_tests
  EntityManagerTests.cpp
  EntitySetTests.cpp
  ComponentArrayTests.cpp
  EcsIntegrationTests.cpp
)

target_link_libraries(pke_ecs_tests
  PRIVATE
    pke::pke_ecs
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(pke_ecs_tests)
```

The snippet above is abridged; the real `tests/CMakeLists.txt` also demotes
GoogleTest's include directories to regular includes on MSVC so a machine-wide
vcpkg copy cannot shadow the pinned version.

Key points:

- The test executable links the real `pke::pke_ecs` target, so it exercises both
  the headers and the compiled sources (`EntityManager.cpp`,
  `systemManager.cpp`).
- `gtest_discover_tests` runs the binary after each build and registers every
  `TEST()` with CTest individually. Adding a new test case therefore requires
  only a rebuild — no CMake edit — but adding a new **file** requires adding it
  to `add_executable`.
- The top-level `CMakeLists.txt` already calls `enable_testing()` and adds this
  directory when `PKE_ECS_BUILD_TESTS=ON`.

---

## 3. Build and run

### Configure once

```bash
cmake -S . -B build -DPKE_ECS_BUILD_TESTS=ON -DPKE_ECS_INSTALL=OFF
```

`PKE_ECS_INSTALL=OFF` is optional; it just skips generating install rules for a
test-only build.

### Multi-config generators (Visual Studio, Xcode)

```bash
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

`-C Debug` is **required** here. Without it CTest looks for an executable that
only exists inside a configuration subfolder and reports "Unable to find
executable".

### Single-config generators (Ninja, Unix Makefiles)

```bash
cmake -S . -B build -DPKE_ECS_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

### Run a single suite, test, or the binary directly

```bash
# All EntitySet tests (CTest name filter is a regular expression)
ctest --test-dir build -C Debug -R EntitySetTests --output-on-failure

# Exactly one test case
ctest --test-dir build -C Debug -R "ComponentArrayTests.InsertAndGetRoundTrip" --output-on-failure

# List every registered test without running it
ctest --test-dir build -C Debug -N

# Verbose output (printed even for passing tests)
ctest --test-dir build -C Debug -V -R EntitySetTests

# Run in parallel and repeat to catch flakiness
ctest --test-dir build -C Debug -j 8 --repeat until-fail:10
```

You can also run the executable directly and use GoogleTest's own flags:

```bash
# Windows: build\tests\Debug\pke_ecs_tests.exe
# Linux/macOS: build/tests/pke_ecs_tests

pke_ecs_tests --gtest_list_tests
pke_ecs_tests --gtest_filter='ComponentArrayTests.*'
pke_ecs_tests --gtest_filter='*Remove*:EntitySetTests.*'
pke_ecs_tests --gtest_repeat=50 --gtest_shuffle
```

---

## 4. How to write a test

### 4.1 Structure: Arrange → Act → Assert

Each test should set up only what it needs, perform one action, and assert the
observable result. Prefer many small tests over one large one.

```cpp
TEST(EntitySetTests, InsertKeepsIdsSorted)
{
    // Arrange
    EntitySet set;

    // Act
    set.insert(5);
    set.insert(1);
    set.insert(3);
    set.insert(2);

    // Assert
    EXPECT_EQ(idsOf(set), (std::vector<EntityID>{1, 2, 3, 5}));
}
```

### 4.2 Naming

- Test suite: `<TypeOrFeature>Tests` (`EntitySetTests`, `SystemManagerTests`).
- Test name: a behavior statement, not a method name
  (`InsertRejectsDuplicates`, not `TestInsert2`).
- File: `PascalCaseTests.cpp`, matching the project convention.

A failing name should read like a bug report:
`ComponentArrayTests.RemoveKeepsRemainingLookupsAndDenseSlotsConsistent`.

### 4.3 Assertions

Use `EXPECT_*` when the rest of the test can still run, `ASSERT_*` when a
failure makes continuing meaningless (null dereference, wrong size before
indexing).

```cpp
EXPECT_EQ(array.count(), 2u);
ASSERT_NE(array.tryGetData(3), nullptr);
EXPECT_EQ(array.tryGetData(3)->value, 33);
```

Common ones:

| Need | Use |
| --- | --- |
| Equality / inequality | `EXPECT_EQ`, `EXPECT_NE` |
| Booleans | `EXPECT_TRUE`, `EXPECT_FALSE` |
| Floating point | `EXPECT_FLOAT_EQ`, `EXPECT_DOUBLE_EQ`, `EXPECT_NEAR` |
| Exceptions | `EXPECT_THROW(expr, std::out_of_range)` |
| No exception | `EXPECT_NO_THROW(expr)` |
| Containers | `EXPECT_EQ(actual, expected)` when the type is comparable, otherwise `::testing::ElementsAre` |

### 4.4 Testing exceptions

Check the exception *type*; do not assert on message text unless the message is
part of the contract.

```cpp
TEST(ComponentArrayTests, GetDataThrowsWhenTheEntityHasNoComponent)
{
    ComponentArray<Health> array;

    EXPECT_THROW(array.getData(7), std::out_of_range);
}
```

### 4.5 Testing systems

Systems are plain `ISystem` implementations. Define a small recording system in
an anonymous namespace and drive it through `SystemManager`; this tests the
integration (signature matching, dispatch) instead of reimplementing it.

```cpp
namespace
{
    struct RecordingSystem : pke::ecs::ISystem
    {
        void init() override {}

        void update(double deltaTime, pke::ecs::ComponentManager&) override
        {
            ++updateCount;
            lastDelta = deltaTime;
        }

        int updateCount = 0;
        double lastDelta = 0.0;
    };
}

TEST(SystemManagerTests, UpdateAndFixedUpdateDispatchTheRightSystems)
{
    SystemManager systemManager;
    ComponentManager componentManager;

    RecordingSystem& frame = systemManager.addSystem<RecordingSystem>();

    systemManager.update(0.5, componentManager);

    EXPECT_EQ(frame.updateCount, 1);
    EXPECT_DOUBLE_EQ(frame.lastDelta, 0.5);
}
```

### 4.6 End-to-end tests

Integration tests wire the three managers together the same way a game would.
This is where regressions in the callback/signature contract surface.

```cpp
TEST(EcsIntegrationTests, MoveSystemMovesMatchingEntities)
{
    EntityManager entityManager;
    ComponentManager componentManager;
    SystemManager systemManager;

    componentManager.registerComponent<Transform>();
    componentManager.registerComponent<Velocity>();

    Signature moveSignature;
    moveSignature.set(componentManager.getComponentType<Transform>());
    moveSignature.set(componentManager.getComponentType<Velocity>());
    systemManager.setSignature<MoveSystem>(moveSignature);
    MoveSystem& moveSystem = systemManager.addSystem<MoveSystem>();

    componentManager.setEntityMutationCallback(
        [&](EntityID entity)
        {
            const Signature signature = componentManager.getEntitySignature(entity);
            entityManager.setSignature(entity, signature);
            systemManager.entitySignatureChanged(entity, signature);
        });

    const Entity entity = entityManager.createEntity();

    Transform transform{};
    transform.scaleX = 1.0f;
    transform.scaleY = 1.0f;
    Velocity velocity{};
    velocity.vx = 60.0f;

    componentManager.addComponent(entity.id, transform);
    componentManager.addComponent(entity.id, velocity);

    systemManager.update(0.5, componentManager);

    EXPECT_FLOAT_EQ(componentManager.getComponent<Transform>(entity.id).x, 30.0f);
}
```

### 4.7 Fixtures and parameterized tests (optional)

Use a fixture only when several tests share non-trivial setup:

```cpp
class ComponentArrayFixture : public ::testing::Test
{
protected:
    void SetUp() override
    {
        array.insertData(0, Health{10});
        array.insertData(1, Health{20});
    }

    pke::ecs::ComponentArray<Health> array;
};
```

Use a parameterized test when the same assertion holds for several inputs:

```cpp
class EntitySetInsertTest : public ::testing::TestWithParam<EntityID> {};

TEST_P(EntitySetInsertTest, InsertThenContains)
{
    EntitySet set;
    EXPECT_TRUE(set.insert(GetParam()));
    EXPECT_TRUE(set.contains(GetParam()));
}

INSTANTIATE_TEST_SUITE_P(Ids, EntitySetInsertTest, ::testing::Values(0u, 1u, 42u));
```

Managers are cheap to construct, so most tests should just create fresh
instances instead of sharing fixtures.

---

## 5. ECS-specific guidelines and pitfalls

These reflect current behavior of the library. Encode the behavior that exists;
if something looks like a bug, discuss it rather than quietly changing the
library to make a test pass.

- **Register components first.** `registerComponent<T>()` before `addComponent`,
  `getComponent`, `getComponentType`, etc. Missing registration trips an
  `assert` in Debug builds (`"Component not registered before use."`).
- **Be careful with `tryGetComponent<T>()` on an unregistered type.** The
  non-const overload asserts in Debug. `hasComponent<T>()` is safe because it
  uses the const path and returns `false`. Register the type, then assert the
  entity lacks the component instead.
- **`EntityManager::hasEntity` is signature-based.** A live entity that owns no
  components has an empty signature and returns `false`. This is tested and
  documented in `HasEntityRequiresANonEmptySignature`.
- **Entity ids are recycled only after the initial free list is drained.**
  `createEntity()` hands out `0..MAX_ENTITIES-1` first; only after all are used
  do destroyed ids come back. Recycling tests must create `MAX_ENTITIES` entities
  first.
- **Dense slot order is unspecified.** `removeData` uses swap-and-pop, so do not
  assert that a component stays in a particular slot. Assert lookups instead, or
  verify that `entityAt(i)` and `componentAt(i)` agree.
- **Do not mutate while iterating.** `ComponentArray::forEach` and `EntitySet`
  iteration both forbid inserting/removing during the loop. Snapshot with
  `ids()` first if a loop body can mutate.
- **`SystemManager::addSystem` does not call `init()`.** Do not assert that
  `init` ran unless the library starts calling it.
- **Every test gets fresh managers.** Avoid static/global state, so tests remain
  order-independent (which is what `--gtest_shuffle` verifies).

---

## 6. Adding tests: checklist

1. Pick the right file. Add a new file only for a new area of behavior.
2. If you add a file, register it in `tests/CMakeLists.txt` under
   `add_executable(pke_ecs_tests ...)`.
3. Use `TEST(SuiteNameTests, BehaviorStatement)`.
4. Keep the test self-contained: construct what you need inside the test.
5. Assert observable behavior, not private implementation details.
6. Add `ASSERT_*` before any dereference/index that depends on a prior check.
7. Rebuild and run:

   ```bash
   cmake --build build --config Debug
   ctest --test-dir build -C Debug --output-on-failure
   ```

8. Run the new test in isolation at least once.
9. Verify Release as well (asserts are disabled there and behavior can differ):

   ```bash
   cmake --build build --config Release
   ctest --test-dir build -C Release --output-on-failure
   ```

---

## 7. Troubleshooting

### CTest cannot find the executable

Multi-config generators build into `build/tests/Debug/...`. Pass the
configuration:

```bash
ctest --test-dir build -C Debug --output-on-failure
```

### A new `TEST()` does not show up in CTest

`gtest_discover_tests` re-runs discovery after the test binary is rebuilt.
Rebuild the target, then re-list:

```bash
cmake --build build --config Debug --target pke_ecs_tests
ctest --test-dir build -C Debug -N
```

If you added a new source file, make sure it is listed in
`tests/CMakeLists.txt`.

### GoogleTest is the wrong version / header looks unrelated

A machine-wide `vcpkg integrate install` injects another gtest copy through
MSVC `/I` paths, which are searched before GoogleTest's own `/external:I`
includes. `tests/CMakeLists.txt` demotes the fetched includes to regular ones on
MSVC so the pinned version always wins. If you still see a foreign gtest path in
errors, delete the build directory and reconfigure.

### FetchContent failed to download

The first configure needs network access to GitHub. Once `build/_deps/` exists
the dependency is cached. If the clone is corrupted, delete `build/_deps` and
reconfigure.

### Tests pass individually but fail together

That usually means shared mutable state. Construct fresh managers per test,
avoid globals/statics, and run `--gtest_shuffle --gtest_repeat=20` to reproduce.

### MSVC Debug build aborts in an assertion

GoogleTest and the library both use `assert`; the message names the failed
condition. Common causes: using a component type before registering it, or
destroying an id outside `MAX_ENTITIES`.

---

## 8. Optional: sanitizers

On GCC/Clang, an ASan + UBSan build catches memory errors that assertions
cannot:

```bash
cmake -S . -B build-asan \
  -DPKE_ECS_BUILD_TESTS=ON \
  -DPKE_ECS_INSTALL=OFF \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

On MSVC, Visual Studio 2022 supports `/fsanitize=address`:

```powershell
cmake -S . -B build-asan -DPKE_ECS_BUILD_TESTS=ON -DPKE_ECS_INSTALL=OFF `
  -DCMAKE_CXX_FLAGS="/fsanitize=address"
cmake --build build-asan --config Debug
ctest --test-dir build-asan -C Debug --output-on-failure
```

---

## 9. What the suite covers today

| Suite | File | Focus |
| --- | --- | --- |
| `EntityManagerTests` | `EntityManagerTests.cpp` | id allocation and recycling, signatures, `hasEntity`, `getEntities`, `Entity` equality |
| `EntitySetTests` | `EntitySetTests.cpp` | sorted/duplicate-free inserts, `erase`/`contains`/`count`, `clear`, snapshot access |
| `ComponentArrayTests` | `ComponentArrayTests.cpp` | insert/get/overwrite, swap-and-pop removal, `has`/`tryGetData`, exception paths, dense iteration, non-trivial payloads |
| `ComponentManagerTests` | `EcsIntegrationTests.cpp` | type ids, add/get/has/remove, mutation/removal callbacks, derived signatures |
| `SystemManagerTests` | `EcsIntegrationTests.cpp` | system lookup, signature matching, destroy cleanup, `update` vs `fixedUpdate`, shutdown |
| `EcsIntegrationTests` | `EcsIntegrationTests.cpp` | full manager wiring with a `MoveSystem` |

Intentionally not covered: `log.hpp` (file-system side effects), install/package
behavior, and the sample component structs (they contain no logic).
