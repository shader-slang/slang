// unit-test-container-pool.cpp

#include "core/slang-list.h"
#include "slang/slang-container-pool.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(containerPoolConstructsSlotsOnDemand, NoRenderApi)
{
    static int liveCount = 0;
    // Count live slots and retain a value to detect invalidated borrows as the pool grows.
    struct Item
    {
        Item() { ++liveCount; }
        ~Item() { --liveCount; }
        int value = 0;
    };

    {
        ObjectPool<Item> pool(kContainerPoolSize);
        SLANG_CHECK(liveCount == 0);

        // Growing the pool must not invalidate earlier borrows. Exercise
        // both ends of the free list and reuse a hole while the rest is live.
        Item* items[kContainerPoolSize];
        for (int i = 0; i < kContainerPoolSize; ++i)
        {
            items[i] = pool.getObject();
            items[i]->value = i;
            SLANG_CHECK(liveCount == i + 1);
        }
        pool.freeObject(items[13]);
        SLANG_CHECK(pool.getObject() == items[13]);
        SLANG_CHECK(liveCount == kContainerPoolSize);
        for (int i = kContainerPoolSize - 1; i >= 0; --i)
        {
            SLANG_CHECK(items[i]->value == i);
            SLANG_CHECK(pool.getObjectIndex(items[i]) == i);
            pool.freeObject(items[i]);
        }
        SLANG_CHECK(pool.getObject() == items[0]);
        pool.freeObject(items[0]);
    }
    SLANG_CHECK(liveCount == 0);
}

static void _fillPointerSet(HashSet<int*>* set, List<int>& values, Index count)
{
    values.setCount(count);
    for (Index i = 0; i < count; i++)
    {
        values[i] = int(i);
        set->add(&values[i]);
    }
}

static void _fillPointerDictionary(Dictionary<int*, int*>* dict, List<int>& values, Index count)
{
    values.setCount(count);
    for (Index i = 0; i < count; i++)
    {
        values[i] = int(i);
        dict->add(&values[i], &values[i]);
    }
}

static size_t _growAndReturnLargeHashSet(ContainerPool& pool, List<int>& values)
{
    auto set = pool.getHashSet<int>();
    _fillPointerSet(set, values, Index(kContainerPoolMinRetireBucketCount));

    auto bucketCount = set->getBucketCount();
    SLANG_CHECK(bucketCount >= kContainerPoolMinRetireBucketCount);
    pool.free(set);
    return bucketCount;
}

static size_t _growAndReturnLargeDictionary(ContainerPool& pool, List<int>& values)
{
    auto dict = pool.getDictionary<int, int>();
    _fillPointerDictionary(dict, values, Index(kContainerPoolMinRetireBucketCount));

    auto bucketCount = dict->getBucketCount();
    SLANG_CHECK(bucketCount >= kContainerPoolMinRetireBucketCount);
    pool.free(dict);
    return bucketCount;
}

SLANG_UNIT_TEST(containerPoolHashSetClearAndDeallocate, NoRenderApi)
{
    HashSet<int> set;
    for (Index i = 0; i < Index(kContainerPoolMinRetireBucketCount); i++)
        set.add(int(i));

    auto largeBucketCount = set.getBucketCount();
    SLANG_CHECK(largeBucketCount >= kContainerPoolMinRetireBucketCount);

    set.clear();
    SLANG_CHECK(set.getCount() == 0);
    SLANG_CHECK(set.getBucketCount() == largeBucketCount);

    set.add(0);
    set.clearAndDeallocate();
    SLANG_CHECK(set.getCount() == 0);
    SLANG_CHECK(set.getBucketCount() < largeBucketCount);
    SLANG_CHECK(set.getBucketCount() < kContainerPoolMinRetireBucketCount);
}

SLANG_UNIT_TEST(containerPoolDictionaryClearAndDeallocate, NoRenderApi)
{
    Dictionary<int, int> dict;
    for (Index i = 0; i < Index(kContainerPoolMinRetireBucketCount); i++)
        dict.add(int(i), int(i));

    auto largeBucketCount = dict.getBucketCount();
    SLANG_CHECK(largeBucketCount >= kContainerPoolMinRetireBucketCount);

    dict.clear();
    SLANG_CHECK(dict.getCount() == 0);
    SLANG_CHECK(dict.getBucketCount() == largeBucketCount);

    dict.add(0, 0);
    dict.clearAndDeallocate();
    SLANG_CHECK(dict.getCount() == 0);
    SLANG_CHECK(dict.getBucketCount() < largeBucketCount);
    SLANG_CHECK(dict.getBucketCount() < kContainerPoolMinRetireBucketCount);
}

SLANG_UNIT_TEST(containerPoolHashSetHysteresisRetiresAfterSecondUnderuse, NoRenderApi)
{
    ContainerPool pool;
    List<int> values;

    auto largeBucketCount = _growAndReturnLargeHashSet(pool, values);

    auto set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() == largeBucketCount);
    _fillPointerSet(set, values, 1);
    pool.free(set);

    set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() == largeBucketCount);
    _fillPointerSet(set, values, 1);
    pool.free(set);

    set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() < largeBucketCount);
    SLANG_CHECK(set->getBucketCount() < kContainerPoolMinRetireBucketCount);
    pool.free(set);
}

SLANG_UNIT_TEST(containerPoolDictionaryHysteresisRetiresAfterSecondUnderuse, NoRenderApi)
{
    ContainerPool pool;
    List<int> values;

    auto largeBucketCount = _growAndReturnLargeDictionary(pool, values);

    auto dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() == largeBucketCount);
    _fillPointerDictionary(dict, values, 1);
    pool.free(dict);

    dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() == largeBucketCount);
    _fillPointerDictionary(dict, values, 1);
    pool.free(dict);

    dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() < largeBucketCount);
    SLANG_CHECK(dict->getBucketCount() < kContainerPoolMinRetireBucketCount);
    pool.free(dict);
}

SLANG_UNIT_TEST(containerPoolHashSetHysteresisResetsAfterSubstantialUse, NoRenderApi)
{
    ContainerPool pool;
    List<int> values;

    auto largeBucketCount = _growAndReturnLargeHashSet(pool, values);

    auto set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() == largeBucketCount);
    _fillPointerSet(set, values, 1);
    pool.free(set);

    set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() == largeBucketCount);
    auto substantialUseCount = Index(largeBucketCount / kContainerPoolRetireUnderuseDivisor + 1);
    _fillPointerSet(set, values, substantialUseCount);
    pool.free(set);

    set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() == largeBucketCount);
    _fillPointerSet(set, values, 1);
    pool.free(set);

    set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() == largeBucketCount);
    _fillPointerSet(set, values, 1);
    pool.free(set);

    set = pool.getHashSet<int>();
    SLANG_CHECK(set->getBucketCount() < largeBucketCount);
    SLANG_CHECK(set->getBucketCount() < kContainerPoolMinRetireBucketCount);
    pool.free(set);
}

SLANG_UNIT_TEST(containerPoolDictionaryHysteresisResetsAfterSubstantialUse, NoRenderApi)
{
    ContainerPool pool;
    List<int> values;

    auto largeBucketCount = _growAndReturnLargeDictionary(pool, values);

    auto dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() == largeBucketCount);
    _fillPointerDictionary(dict, values, 1);
    pool.free(dict);

    dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() == largeBucketCount);
    auto substantialUseCount = Index(largeBucketCount / kContainerPoolRetireUnderuseDivisor + 1);
    _fillPointerDictionary(dict, values, substantialUseCount);
    pool.free(dict);

    dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() == largeBucketCount);
    _fillPointerDictionary(dict, values, 1);
    pool.free(dict);

    dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() == largeBucketCount);
    _fillPointerDictionary(dict, values, 1);
    pool.free(dict);

    dict = pool.getDictionary<int, int>();
    SLANG_CHECK(dict->getBucketCount() < largeBucketCount);
    SLANG_CHECK(dict->getBucketCount() < kContainerPoolMinRetireBucketCount);
    pool.free(dict);
}
