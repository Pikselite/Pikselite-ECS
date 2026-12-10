#include <pke/ecs/managers/EntityManager.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

namespace
{
    using pke::ecs::Entity;
    using pke::ecs::EntityID;
    using pke::ecs::EntityManager;
    using pke::ecs::MAX_ENTITIES;
    using pke::ecs::Signature;

    Signature signatureWith(std::size_t bit)
    {
        Signature signature;
        signature.set(bit);
        return signature;
    }
} // namespace

TEST(EntityManagerTests, CreateEntityHandsOutSequentialIds)
{
    EntityManager entityManager;

    EXPECT_EQ(entityManager.createEntity().id, 0u);
    EXPECT_EQ(entityManager.createEntity().id, 1u);
    EXPECT_EQ(entityManager.createEntity().id, 2u);
}

TEST(EntityManagerTests, DestroyedIdsAreRecycledOnceTheFreeListIsDrained)
{
    EntityManager entityManager;

    // The manager pre-fills its free list with 0..MAX_ENTITIES-1, so a freed id
    // is only handed out again after the initial range has been exhausted.
    for (EntityID id = 0; id < MAX_ENTITIES; ++id)
    {
        EXPECT_EQ(entityManager.createEntity().id, id);
    }

    entityManager.destroyEntity(3);
    entityManager.destroyEntity(7);

    EXPECT_EQ(entityManager.createEntity().id, 3u);
    EXPECT_EQ(entityManager.createEntity().id, 7u);
}

TEST(EntityManagerTests, DestroyResetsTheEntitySignature)
{
    EntityManager entityManager;

    const Entity entity = entityManager.createEntity();
    entityManager.setSignature(entity.id, signatureWith(2));
    EXPECT_TRUE(entityManager.getSignature(entity.id).test(2));

    entityManager.destroyEntity(entity.id);
    EXPECT_FALSE(entityManager.getSignature(entity.id).any());

    // Drain the initial free list and recycle the id; the new entity must start
    // with a clean signature.
    for (EntityID id = 1; id < MAX_ENTITIES; ++id)
    {
        entityManager.createEntity();
    }

    const Entity recycled = entityManager.createEntity();
    EXPECT_EQ(recycled.id, entity.id);
    EXPECT_FALSE(entityManager.getSignature(recycled.id).any());
}

TEST(EntityManagerTests, SetAndGetSignatureRoundTrip)
{
    EntityManager entityManager;
    const Entity entity = entityManager.createEntity();

    Signature signature = signatureWith(0);
    signature.set(5);
    entityManager.setSignature(entity.id, signature);

    EXPECT_EQ(entityManager.getSignature(entity.id), signature);
}

TEST(EntityManagerTests, HasEntityRequiresANonEmptySignature)
{
    // Documents current behaviour: an entity is "present" once it owns at least
    // one component, not merely after createEntity().
    EntityManager entityManager;
    const Entity entity = entityManager.createEntity();

    EXPECT_FALSE(entityManager.hasEntity(entity.id));

    entityManager.setSignature(entity.id, signatureWith(1));
    EXPECT_TRUE(entityManager.hasEntity(entity.id));
    EXPECT_TRUE(entityManager.hasEntity(entity));

    entityManager.destroyEntity(entity.id);
    EXPECT_FALSE(entityManager.hasEntity(entity.id));
}

TEST(EntityManagerTests, GetEntitiesReturnsOnlyEntitiesWithASignature)
{
    EntityManager entityManager;

    const Entity first = entityManager.createEntity();
    entityManager.createEntity(); // no signature, must be skipped
    const Entity third = entityManager.createEntity();

    entityManager.setSignature(first.id, signatureWith(0));
    entityManager.setSignature(third.id, signatureWith(1));

    const std::vector<Entity*> entities = entityManager.getEntities();

    ASSERT_EQ(entities.size(), 2u);
    EXPECT_EQ(entities[0]->id, first.id);
    EXPECT_EQ(entities[1]->id, third.id);
}

TEST(EntityManagerTests, EntityEqualityComparesIds)
{
    EXPECT_EQ(Entity(3), Entity(3));
    EXPECT_NE(Entity(3), Entity(4));
}
