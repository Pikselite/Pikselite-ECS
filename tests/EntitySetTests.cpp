#include <pke/ecs/entitySet.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace
{
    using pke::ecs::EntityID;
    using pke::ecs::EntitySet;

    std::vector<EntityID> idsOf(const EntitySet& set)
    {
        return std::vector<EntityID>(set.begin(), set.end());
    }
} // namespace

TEST(EntitySetTests, InsertKeepsIdsSorted)
{
    EntitySet set;

    EXPECT_TRUE(set.insert(5));
    EXPECT_TRUE(set.insert(1));
    EXPECT_TRUE(set.insert(3));
    EXPECT_TRUE(set.insert(2));

    EXPECT_EQ(idsOf(set), (std::vector<EntityID>{1, 2, 3, 5}));
}

TEST(EntitySetTests, InsertRejectsDuplicates)
{
    EntitySet set;

    EXPECT_TRUE(set.insert(7));
    EXPECT_FALSE(set.insert(7));

    EXPECT_EQ(set.size(), 1u);
    EXPECT_EQ(set.count(7), 1u);
    EXPECT_EQ(idsOf(set), (std::vector<EntityID>{7}));
}

TEST(EntitySetTests, EraseReturnsNumberOfRemovedIds)
{
    EntitySet set;
    set.insert(1);
    set.insert(2);

    EXPECT_EQ(set.erase(2), 1u);
    EXPECT_EQ(set.erase(2), 0u);
    EXPECT_EQ(set.erase(9), 0u);
    EXPECT_EQ(set.size(), 1u);

    set.insert(3);
    set.insert(4);
    set.erase(3);
    EXPECT_EQ(idsOf(set), (std::vector<EntityID>{1, 4}));
}

TEST(EntitySetTests, ContainsAndCountReflectMembership)
{
    EntitySet set;
    set.insert(42);

    EXPECT_TRUE(set.contains(42));
    EXPECT_FALSE(set.contains(43));
    EXPECT_EQ(set.count(42), 1u);
    EXPECT_EQ(set.count(43), 0u);
}

TEST(EntitySetTests, EmptyAndClear)
{
    EntitySet set;

    EXPECT_TRUE(set.empty());
    EXPECT_EQ(set.size(), 0u);

    set.insert(1);
    EXPECT_FALSE(set.empty());

    set.clear();
    EXPECT_TRUE(set.empty());
    EXPECT_EQ(set.size(), 0u);
    EXPECT_EQ(set.begin(), set.end());
}

TEST(EntitySetTests, IdsReturnsSortedContiguousStorage)
{
    EntitySet set;
    set.insert(4);
    set.insert(2);
    set.insert(8);

    EXPECT_EQ(set.ids(), (std::vector<EntityID>{2, 4, 8}));
    EXPECT_EQ(idsOf(set), set.ids());
}
