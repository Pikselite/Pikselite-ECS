# pke-ecs

Lightweight **Entity Component System (ECS)** extracted from the
[Pikselite Engine](https://github.com/Pikselite).

An ECS splits game objects into three pieces:

- **Entities** are plain IDs with no data of their own.
- **Components** are small structs holding data (`Transform`, `Velocity`, …).
- **Systems** contain the logic and run over the entities that own a matching set of components.

`pke-ecs` keeps that model small and fast: components live in dense, contiguous
arrays, entity lookups are a bounds check plus one indirection, and systems are
selected by a 32-bit signature.

## Features

- C++17, no external dependencies.
- Dense component storage with O(1), hash-free lookup by entity id.
- Swap-and-pop removal keeps components packed for cache-friendly iteration.
- Signature-based system matching, with separate `update` and `fixedUpdate` passes.
- Installable CMake package (`pke::pke_ecs`) with a generated config file.
- Optional sample components (`Transform`, `Velocity`) and a file logger.

## Quick start

### With `FetchContent`

```cmake
include(FetchContent)
FetchContent_Declare(
  pke_ecs
  GIT_REPOSITORY https://github.com/Pikselite/Pikselite-ECS.git
  GIT_TAG main
)
FetchContent_MakeAvailable(pke_ecs)

target_link_libraries(your_target PRIVATE pke::pke_ecs)
```

### From an installed package

```cmake
find_package(pke_ecs REQUIRED)
target_link_libraries(your_target PRIVATE pke::pke_ecs)
```

## Example

There is no single `World` class: you own the three managers and wire them
together. Signatures are refreshed through `ComponentManager`'s mutation
callback, which keeps entities, components, and systems in sync.

```cpp
#include <pke/ecs/entity.hpp>
#include <pke/ecs/ISystem.hpp>
#include <pke/ecs/managers/EntityManager.hpp>
#include <pke/ecs/managers/ComponentManager.hpp>
#include <pke/ecs/managers/SystemManager.hpp>
#include <pke/ecs/components/transformComponent.hpp>
#include <pke/ecs/components/velocityComponent.hpp>

using namespace pke::ecs;
using Transform = pke::ecs::components::Transform;
using Velocity = pke::ecs::components::Velocity;

// A system runs once per frame over every entity whose signature matches.
struct MoveSystem : ISystem
{
    void init() override {}

    void update(double deltaTime, ComponentManager& componentManager) override
    {
        for (EntityID entity : entities)
        {
            Transform& transform = componentManager.getComponent<Transform>(entity);
            const Velocity& velocity = componentManager.getComponent<Velocity>(entity);

            transform.x += velocity.vx * static_cast<float>(deltaTime);
            transform.y += velocity.vy * static_cast<float>(deltaTime);
        }
    }
};

int main()
{
    EntityManager entityManager;
    ComponentManager componentManager;
    SystemManager systemManager;

    componentManager.registerComponent<Transform>();
    componentManager.registerComponent<Velocity>();

    // MoveSystem requires both Transform and Velocity.
    Signature moveSignature;
    moveSignature.set(componentManager.getComponentType<Transform>());
    moveSignature.set(componentManager.getComponentType<Velocity>());
    systemManager.setSignature<MoveSystem>(moveSignature);
    systemManager.addSystem<MoveSystem>();

    // Recompute the entity's signature and refresh system matches on every change.
    auto refreshMatches = [&](EntityID entity)
    {
        const Signature signature = componentManager.getEntitySignature(entity);
        entityManager.setSignature(entity, signature);
        systemManager.entitySignatureChanged(entity, signature);
    };
    componentManager.setEntityMutationCallback(refreshMatches);

    Entity entity = entityManager.createEntity();

    Transform transform{};
    transform.x = 0.0f;
    transform.y = 0.0f;
    transform.rotation = 0.0f;
    transform.scaleX = 1.0f;
    transform.scaleY = 1.0f;

    Velocity velocity{};
    velocity.vx = 10.0f;
    velocity.vy = 0.0f;

    componentManager.addComponent(entity.id, transform);
    componentManager.addComponent(entity.id, velocity);

    // Runs MoveSystem: the entity now matches its signature.
    systemManager.update(1.0 / 60.0, componentManager);

    return 0;
}
```

### Things worth knowing

- Up to **32 component types** can be registered (`Signature` is a `std::bitset<32>`).
- Up to **5000 live entities** by default (`MAX_ENTITIES` in `entity.hpp`).
- `getComponent<T>()` throws if the entity has no `T`; use `tryGetComponent<T>()` for a
  nullable lookup.
- `ComponentArray` exposes `forEach`, `componentAt`, and `entityAt` for dense
  iteration. Do not add or remove components of that type while iterating.
- `EntitySet` is sorted and contiguous. Inserting or erasing invalidates iterators,
  so snapshot the set if a loop body can add or remove entities.
- When an entity is destroyed, call `componentManager.entityDestroyed(id)`,
  `systemManager.entityDestroyed(id)`, then `entityManager.destroyEntity(id)`.

## Repository layout

```text
include/pke/ecs/            Public headers
  entity.hpp                EntityID and Entity
  signature.hpp             Signature (std::bitset<32>)
  ISystem.hpp               System interface
  entitySet.hpp             Sorted, contiguous entity-id set
  componentArray.hpp        Dense component storage
  IComponentArray.hpp       Type-erased storage interface
  componentTypeId.hpp       Per-type dense ids
  log.hpp                   File logger
  components/               Sample components (Transform, Velocity)
  managers/                 EntityManager, ComponentManager, SystemManager
src/                        EntityManager.cpp, systemManager.cpp
cmake/                      Installed CMake package config
tests/                      Test suite (GoogleTest + CTest, see docs/testing.md)
```

## Building from source

Requirements: CMake 3.21+ and a C++17 compiler.

```bash
cmake -B build -DPKE_ECS_BUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

On a single-config generator (Makefiles, Ninja), drop `--config Debug` and
`-C Debug`.

`PKE_ECS_BUILD_TESTS` defaults to `OFF`; enabling it builds the GoogleTest
suite and registers every `TEST()` with CTest. The first configure needs network
access to fetch GoogleTest, which is then cached in `build/_deps/`. See
[`docs/testing.md`](./docs/testing.md) for the full testing guide. To install:

```bash
cmake --install build --prefix <install-prefix>
```

## Contributing

Contributions are welcome — see [`CONTRIBUTING.md`](./CONTRIBUTING.md) for setup,
coding conventions, and the pull request workflow, and
[`docs/testing.md`](./docs/testing.md) for writing and running tests.

## Thanks

We would like to thank all contributors and users of this project.

- [JsuisSayker](https://github.com/JsuisSayker)
- [arthurgauffre](https://github.com/arthurgauffre)
- [Cedric-VILLEMONAIS](https://github.com/Cedric-VILLEMONAIS)
- ...

## License

[MIT](./LICENSE)
