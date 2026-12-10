#include <pke/ecs/componentArray.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    using pke::ecs::ComponentArray;
    using pke::ecs::EntityID;
    using pke::ecs::MAX_ENTITY_ID;

    struct Health
    {
        int value = 0;
    };

    struct Tagged
    {
        std::string name;
    };
} // namespace

TEST(ComponentArrayTests, InsertAndGetRoundTrip)
{
    ComponentArray<Health> array;

    array.insertData(10, Health{100});

    EXPECT_EQ(array.count(), 1u);
    EXPECT_TRUE(array.has(10));
    EXPECT_EQ(array.getData(10).value, 100);
}

TEST(ComponentArrayTests, InsertingTheSameEntityOverwritesWithoutGrowing)
{
    ComponentArray<Health> array;

    array.insertData(10, Health{1});
    array.insertData(10, Health{2});

    EXPECT_EQ(array.count(), 1u);
    EXPECT_EQ(array.getData(10).value, 2);
}

TEST(ComponentArrayTests, RemoveKeepsRemainingLookupsAndDenseSlotsConsistent)
{
    ComponentArray<Health> array;
    array.insertData(0, Health{10});
    array.insertData(1, Health{20});
    array.insertData(2, Health{30});

    array.removeData(1);

    EXPECT_EQ(array.count(), 2u);
    EXPECT_FALSE(array.has(1));
    EXPECT_EQ(array.getData(0).value, 10);
    EXPECT_EQ(array.getData(2).value, 30);

    // Slot order is unspecified, but the sparse and dense tables must agree.
    for (std::size_t slot = 0; slot < array.count(); ++slot)
    {
        EXPECT_EQ(&array.componentAt(slot), &array.getData(array.entityAt(slot)));
    }
}

TEST(ComponentArrayTests, RemoveMissingEntityIsANoOp)
{
    ComponentArray<Health> array;

    EXPECT_NO_THROW(array.removeData(0));
    EXPECT_EQ(array.count(), 0u);

    array.insertData(5, Health{5});
    EXPECT_NO_THROW(array.removeData(99));
    EXPECT_EQ(array.count(), 1u);
    EXPECT_TRUE(array.has(5));
}

TEST(ComponentArrayTests, HasAndTryGetDataReportPresence)
{
    ComponentArray<Health> array;
    array.insertData(3, Health{33});

    EXPECT_TRUE(array.has(3));
    ASSERT_NE(array.tryGetData(3), nullptr);
    EXPECT_EQ(array.tryGetData(3)->value, 33);

    EXPECT_FALSE(array.has(4));
    EXPECT_EQ(array.tryGetData(4), nullptr);
}

TEST(ComponentArrayTests, GetDataThrowsWhenTheEntityHasNoComponent)
{
    ComponentArray<Health> array;

    EXPECT_THROW(array.getData(7), std::out_of_range);
}

TEST(ComponentArrayTests, InsertRejectsEntityIdsPastTheSparseTableLimit)
{
    ComponentArray<Health> array;

    EXPECT_THROW(array.insertData(MAX_ENTITY_ID + 1, Health{}), std::runtime_error);
}

TEST(ComponentArrayTests, EntityDestroyedRemovesTheComponent)
{
    ComponentArray<Health> array;
    array.insertData(9, Health{9});

    array.entityDestroyed(9);

    EXPECT_FALSE(array.has(9));
    EXPECT_EQ(array.count(), 0u);
}

TEST(ComponentArrayTests, DenseIterationVisitsEveryComponent)
{
    ComponentArray<Health> array;
    array.insertData(0, Health{0});
    array.insertData(5, Health{50});
    array.insertData(9, Health{90});

    std::vector<EntityID> visited;
    array.forEach(
        [&](EntityID id, Health& health)
        {
            visited.push_back(id);
            EXPECT_EQ(health.value, static_cast<int>(id) * 10);
        });

    EXPECT_EQ(visited.size(), 3u);
    std::sort(visited.begin(), visited.end());
    EXPECT_EQ(visited, (std::vector<EntityID>{0, 5, 9}));
}

TEST(ComponentArrayTests, NonTrivialPayloadsSurviveSwapAndPopRemoval)
{
    ComponentArray<Tagged> array;
    array.insertData(0, Tagged{"zero"});
    array.insertData(1, Tagged{"one"});
    array.insertData(2, Tagged{"two"});

    array.removeData(0);

    EXPECT_EQ(array.count(), 2u);
    EXPECT_EQ(array.getData(1).name, "one");
    EXPECT_EQ(array.getData(2).name, "two");
}
