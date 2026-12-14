#include <pke/ecs/ISystem.hpp>
#include <pke/ecs/components/transformComponent.hpp>
#include <pke/ecs/components/velocityComponent.hpp>
#include <pke/ecs/managers/ComponentManager.hpp>
#include <pke/ecs/managers/EntityManager.hpp>
#include <pke/ecs/managers/SystemManager.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <typeindex>
#include <typeinfo>
#include <vector>

namespace
{
    using pke::ecs::ComponentManager;
    using pke::ecs::Entity;
    using pke::ecs::EntityID;
    using pke::ecs::EntityManager;
    using pke::ecs::ISystem;
    using pke::ecs::Signature;
    using pke::ecs::SystemManager;
    using Transform = pke::ecs::components::Transform;
    using Velocity = pke::ecs::components::Velocity;

    struct RecordingSystem : ISystem
    {
        void init() override {}

        void update(double deltaTime, ComponentManager& /*componentManager*/) override
        {
            ++updateCount;
            lastDelta = deltaTime;
        }

        int updateCount = 0;
        double lastDelta = 0.0;
    };

    struct FixedRecordingSystem : RecordingSystem
    {
        bool runsAtFixedStep() const override
        {
            return true;
        }
    };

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
} // namespace

TEST(ComponentManagerTests, RegisteredTypesGetUniqueStableIds)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();
    componentManager.registerComponent<Velocity>();

    const pke::ecs::ComponentType transformType = componentManager.getComponentType<Transform>();
    const pke::ecs::ComponentType velocityType = componentManager.getComponentType<Velocity>();

    EXPECT_NE(transformType, velocityType);
    EXPECT_EQ(componentManager.getComponentType<Transform>(), transformType);
    EXPECT_EQ(componentManager.getComponentType<Velocity>(), velocityType);
}

TEST(ComponentManagerTests, AddGetHasAndRemoveComponent)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();

    Transform transform{};
    transform.x = 3.0f;
    transform.y = 4.0f;
    transform.scaleX = 1.0f;
    transform.scaleY = 1.0f;

    componentManager.addComponent(1, transform);

    EXPECT_TRUE(componentManager.hasComponent<Transform>(1));
    EXPECT_EQ(componentManager.getComponent<Transform>(1).x, 3.0f);
    ASSERT_NE(componentManager.tryGetComponent<Transform>(1), nullptr);
    EXPECT_EQ(componentManager.tryGetComponent<Transform>(1)->y, 4.0f);

    // An unregistered component type is reported as absent rather than crashing.
    EXPECT_FALSE(componentManager.hasComponent<Velocity>(1));

    componentManager.removeComponent<Transform>(1);

    EXPECT_FALSE(componentManager.hasComponent<Transform>(1));
    EXPECT_EQ(componentManager.tryGetComponent<Transform>(1), nullptr);
}

TEST(ComponentManagerTests, MutationAndRemovalCallbacksFire)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();

    int mutationCount = 0;
    int removalCount = 0;
    std::vector<EntityID> mutated;
    std::type_index removedType = std::type_index(typeid(void));

    componentManager.setEntityMutationCallback(
        [&](EntityID entity)
        {
            ++mutationCount;
            mutated.push_back(entity);
        });
    componentManager.setComponentRemovalCallback(
        [&](EntityID /*entity*/, const std::type_index& type)
        {
            ++removalCount;
            removedType = type;
        });

    componentManager.addComponent(4, Transform{});
    EXPECT_EQ(mutationCount, 1);

    componentManager.removeComponent<Transform>(4);
    EXPECT_EQ(removalCount, 1);
    EXPECT_EQ(removedType, std::type_index(typeid(Transform)));
    EXPECT_EQ(mutationCount, 2);
    EXPECT_EQ(mutated, (std::vector<EntityID>{4, 4}));
}

TEST(ComponentManagerTests, EntitySignatureReflectsOwnedComponents)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();
    componentManager.registerComponent<Velocity>();

    const pke::ecs::ComponentType transformType =
        componentManager.getComponentType<Transform>();
    const pke::ecs::ComponentType velocityType =
        componentManager.getComponentType<Velocity>();

    componentManager.addComponent(0, Transform{});
    Signature signature = componentManager.getEntitySignature(0);
    EXPECT_TRUE(signature.test(transformType));
    EXPECT_FALSE(signature.test(velocityType));

    componentManager.addComponent(0, Velocity{});
    signature = componentManager.getEntitySignature(0);
    EXPECT_TRUE(signature.test(transformType));
    EXPECT_TRUE(signature.test(velocityType));

    componentManager.removeComponent<Velocity>(0);
    signature = componentManager.getEntitySignature(0);
    EXPECT_TRUE(signature.test(transformType));
    EXPECT_FALSE(signature.test(velocityType));
}

TEST(ComponentManagerTests, EntityDestroyedRemovesTheEntityFromEveryArray)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();
    componentManager.registerComponent<Velocity>();

    componentManager.addComponent(2, Transform{});
    componentManager.addComponent(2, Velocity{});

    componentManager.entityDestroyed(2);

    EXPECT_FALSE(componentManager.hasComponent<Transform>(2));
    EXPECT_FALSE(componentManager.hasComponent<Velocity>(2));
}

TEST(SystemManagerTests, AddSystemReturnsTheStoredInstance)
{
    SystemManager systemManager;

    RecordingSystem& system = systemManager.addSystem<RecordingSystem>();

    EXPECT_EQ(&system, systemManager.getSystem<RecordingSystem>());
    EXPECT_EQ(systemManager.getSystem<FixedRecordingSystem>(), nullptr);
}

TEST(SystemManagerTests, EntitiesAreMatchedAndUnmatchedBySignature)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();
    componentManager.registerComponent<Velocity>();

    SystemManager systemManager;
    const RecordingSystem& system = systemManager.addSystem<RecordingSystem>();

    Signature transformOnly;
    transformOnly.set(componentManager.getComponentType<Transform>());
    systemManager.setSignature<RecordingSystem>(transformOnly);

    Signature transformAndVelocity = transformOnly;
    transformAndVelocity.set(componentManager.getComponentType<Velocity>());

    systemManager.entitySignatureChanged(1, transformAndVelocity);
    EXPECT_TRUE(system.entities.contains(1));

    systemManager.entitySignatureChanged(2, Signature());
    EXPECT_FALSE(system.entities.contains(2));

    systemManager.entitySignatureChanged(1, Signature());
    EXPECT_FALSE(system.entities.contains(1));
}

TEST(SystemManagerTests, EntityDestroyedErasesItFromEverySystem)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();

    SystemManager systemManager;
    const RecordingSystem& system = systemManager.addSystem<RecordingSystem>();

    Signature signature;
    signature.set(componentManager.getComponentType<Transform>());
    systemManager.setSignature<RecordingSystem>(signature);

    systemManager.entitySignatureChanged(3, signature);
    ASSERT_TRUE(system.entities.contains(3));

    systemManager.entityDestroyed(3);
    EXPECT_FALSE(system.entities.contains(3));
}

TEST(SystemManagerTests, UpdateAndFixedUpdateDispatchTheRightSystems)
{
    SystemManager systemManager;
    ComponentManager componentManager;

    RecordingSystem& frameSystem = systemManager.addSystem<RecordingSystem>();
    FixedRecordingSystem& fixedSystem = systemManager.addSystem<FixedRecordingSystem>();

    systemManager.update(0.5, componentManager);

    EXPECT_EQ(frameSystem.updateCount, 1);
    EXPECT_DOUBLE_EQ(frameSystem.lastDelta, 0.5);
    EXPECT_EQ(fixedSystem.updateCount, 0);

    systemManager.fixedUpdate(0.25, componentManager);

    EXPECT_EQ(frameSystem.updateCount, 1);
    EXPECT_EQ(fixedSystem.updateCount, 1);
    EXPECT_DOUBLE_EQ(fixedSystem.lastDelta, 0.25);
}

TEST(SystemManagerTests, ShutdownAllShutsDownSystemsAndClearsEntities)
{
    ComponentManager componentManager;
    componentManager.registerComponent<Transform>();

    SystemManager systemManager;

    struct ShutdownSystem : RecordingSystem
    {
        void shutdown() override
        {
            ++shutdownCount;
        }

        int shutdownCount = 0;
    };

    ShutdownSystem& system = systemManager.addSystem<ShutdownSystem>();

    Signature signature;
    signature.set(componentManager.getComponentType<Transform>());
    systemManager.setSignature<ShutdownSystem>(signature);
    systemManager.entitySignatureChanged(1, signature);
    ASSERT_EQ(system.entities.size(), 1u);

    systemManager.shutdownAll();

    EXPECT_EQ(system.shutdownCount, 1);
    EXPECT_TRUE(system.entities.empty());
}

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
    const MoveSystem& moveSystem = systemManager.addSystem<MoveSystem>();

    // Keep signatures and system membership in sync on every component change,
    // exactly as the README's example does.
    componentManager.setEntityMutationCallback(
        [&](EntityID entity)
        {
            const Signature signature = componentManager.getEntitySignature(entity);
            entityManager.setSignature(entity, signature);
            systemManager.entitySignatureChanged(entity, signature);
        });

    const Entity entity = entityManager.createEntity();

    Transform transform{};
    transform.x = 0.0f;
    transform.y = 0.0f;
    transform.scaleX = 1.0f;
    transform.scaleY = 1.0f;

    Velocity velocity{};
    velocity.vx = 60.0f;
    velocity.vy = -30.0f;

    componentManager.addComponent(entity.id, transform);
    EXPECT_TRUE(moveSystem.entities.empty()); // not enough components yet

    componentManager.addComponent(entity.id, velocity);
    EXPECT_TRUE(moveSystem.entities.contains(entity.id));

    systemManager.update(0.5, componentManager);

    EXPECT_FLOAT_EQ(componentManager.getComponent<Transform>(entity.id).x, 30.0f);
    EXPECT_FLOAT_EQ(componentManager.getComponent<Transform>(entity.id).y, -15.0f);

    // Removing a required component unmatches the entity.
    componentManager.removeComponent<Velocity>(entity.id);
    EXPECT_FALSE(moveSystem.entities.contains(entity.id));
}
