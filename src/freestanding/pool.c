#include <crust/pool.h>

//
static Crust_GenerationalHandle crustGenerationalHandlePoolAdvanceGeneration(Crust_GenerationalHandlePool *pool, usize index, usize prev_generation, usize max_generation)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(pool->generations != CRUST_NULL);
	CRUST_ASSERT(index < pool->capacity);
	CRUST_ASSERT(max_generation > 0);

	Crust_GenerationalHandle result;
	result.index = index;
	result.generation = crustMaxUSize(1, (prev_generation + 1) % max_generation);

	pool->generations[index] = result.generation;
	return result;
}

//
CRUST_APIENTRY Crust_GenerationalHandlePool crustGenerationalHandlePoolInit(void)
{
	Crust_GenerationalHandlePool result;
	result.generations = CRUST_NULL;
	result.prevs = CRUST_NULL;
	result.nexts = CRUST_NULL;
	result.capacity = 0;

	result.free_head = CRUST_USIZE_MAX;

	result.used_head = CRUST_USIZE_MAX;
	result.used_tail = CRUST_USIZE_MAX;

	return result;
}

CRUST_APIENTRY usize crustGenerationalHandlePoolFootprint(usize capacity)
{
	CRUST_ASSERT(capacity > 0);

	usize array_size = crustAllocatorSizeAdd(crustAllocatorSizeMul(sizeof(usize), capacity), CRUST_ALIGNOF(usize) - 1);
	return crustAllocatorSizeMul(3, array_size);
}

CRUST_APIENTRY u8 crustGenerationalHandlePoolAlloc(Crust_Allocator allocator, Crust_GenerationalHandlePool *pool, usize capacity)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(capacity > 0);

	*pool = crustGenerationalHandlePoolInit();
	return crustGenerationalHandlePoolGrow(allocator, pool, capacity);
}

CRUST_APIENTRY void crustGenerationalHandlePoolFree(Crust_Allocator allocator, Crust_GenerationalHandlePool *pool)
{
	CRUST_ASSERT(pool != CRUST_NULL);

	crustFreeArray(allocator, pool->generations, usize, pool->capacity);
	crustFreeArray(allocator, pool->prevs, usize, pool->capacity);
	crustFreeArray(allocator, pool->nexts, usize, pool->capacity);

	*pool = crustGenerationalHandlePoolInit();
}

CRUST_APIENTRY u8 crustGenerationalHandlePoolGrow(Crust_Allocator allocator, Crust_GenerationalHandlePool *pool, usize new_capacity)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(pool->capacity < new_capacity);

	Crust_GenerationalHandlePool new_pool;
	new_pool.generations = crustAllocArray(allocator, usize, new_capacity);
	new_pool.prevs = crustAllocArray(allocator, usize, new_capacity);
	new_pool.nexts = crustAllocArray(allocator, usize, new_capacity);
	new_pool.capacity = new_capacity;

	if (new_pool.generations == CRUST_NULL || new_pool.prevs == CRUST_NULL || new_pool.nexts == CRUST_NULL)
	{
		crustGenerationalHandlePoolFree(allocator, &new_pool);
		return 0;
	}

	for (usize i = 0; i < pool->capacity; ++i)
	{
		new_pool.nexts[i] = pool->nexts[i];
		new_pool.prevs[i] = pool->prevs[i];
		new_pool.generations[i] = pool->generations[i];

		if (pool->generations[i] == 0 && pool->nexts[i] == CRUST_USIZE_MAX)
			new_pool.nexts[i] = pool->capacity;
	}

	for (usize i = pool->capacity; i < new_capacity; ++i)
	{
		new_pool.nexts[i] = (i + 1 < new_capacity) ? i + 1 : CRUST_USIZE_MAX;
		new_pool.prevs[i] = 0;
		new_pool.generations[i] = 0;
	}

	new_pool.free_head = (pool->free_head != CRUST_USIZE_MAX) ? pool->free_head : pool->capacity;

	new_pool.used_head = pool->used_head;
	new_pool.used_tail = pool->used_tail;

	crustGenerationalHandlePoolFree(allocator, pool);
	*pool = new_pool;

	return 1;
}

CRUST_APIENTRY u32 crustGenerationalHandlePoolCheck(const Crust_GenerationalHandlePool *pool, Crust_GenerationalHandle handle)
{
	CRUST_ASSERT(pool != CRUST_NULL);

	if (handle.index >= pool->capacity)
		return 0;

	usize generation = pool->generations[handle.index];

	if (generation == 0 || generation != handle.generation)
		return 0;

	return 1;
}

CRUST_APIENTRY Crust_GenerationalHandle crustGenerationalHandlePoolAdd(Crust_GenerationalHandlePool *pool, usize max_generation)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(max_generation > 0);

	if (pool->free_head == CRUST_USIZE_MAX)
	{
		Crust_GenerationalHandle result;
		result.index = 0;
		result.generation = 0;

		return result;
	}

	CRUST_ASSERT(pool->prevs != CRUST_NULL);
	CRUST_ASSERT(pool->nexts != CRUST_NULL);
	CRUST_ASSERT(pool->generations != CRUST_NULL);

	usize index = pool->free_head;
	usize prev_generation = pool->prevs[index];

	pool->free_head = pool->nexts[index];

	pool->prevs[index] = pool->used_tail;
	pool->nexts[index] = CRUST_USIZE_MAX;

	if (pool->used_tail == CRUST_USIZE_MAX)
	{
		CRUST_ASSERT(pool->used_head == CRUST_USIZE_MAX);
		pool->used_head = index;
	}
	else
		pool->nexts[pool->used_tail] = index;

	pool->used_tail = index;

	return crustGenerationalHandlePoolAdvanceGeneration(pool, index, prev_generation, max_generation);
}

CRUST_APIENTRY Crust_GenerationalHandle crustGenerationalHandlePoolRenew(Crust_GenerationalHandlePool *pool, Crust_GenerationalHandle handle, usize max_generation)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(pool->generations != CRUST_NULL);
	CRUST_ASSERT(crustGenerationalHandlePoolCheck(pool, handle) != 0);

	return crustGenerationalHandlePoolAdvanceGeneration(pool, handle.index, handle.generation, max_generation);
}

CRUST_APIENTRY void crustGenerationalHandlePoolRemove(Crust_GenerationalHandlePool *pool, Crust_GenerationalHandle handle)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(pool->prevs != CRUST_NULL);
	CRUST_ASSERT(pool->nexts != CRUST_NULL);
	CRUST_ASSERT(pool->generations != CRUST_NULL);
	CRUST_ASSERT(pool->used_tail != CRUST_USIZE_MAX);
	CRUST_ASSERT(crustGenerationalHandlePoolCheck(pool, handle) != 0);

	usize index = handle.index;
	usize next = pool->nexts[index];
	usize prev = pool->prevs[index];

	if (prev != CRUST_USIZE_MAX)
		pool->nexts[prev] = next;
	else
		pool->used_head = next;

	if (next != CRUST_USIZE_MAX)
		pool->prevs[next] = prev;
	else
		pool->used_tail = prev;

	pool->prevs[index] = handle.generation;
	pool->generations[index] = 0;
	pool->nexts[index] = pool->free_head;
	pool->free_head = index;
}

CRUST_APIENTRY Crust_GenerationalHandle crustGenerationalHandlePoolHead(const Crust_GenerationalHandlePool *pool)
{
	CRUST_ASSERT(pool != CRUST_NULL);

	Crust_GenerationalHandle result;
	result.index = pool->used_head;
	result.generation = 0;

	if (result.index != CRUST_USIZE_MAX)
		result.generation = pool->generations[result.index];

	return result;
}

CRUST_APIENTRY Crust_GenerationalHandle crustGenerationalHandlePoolTail(const Crust_GenerationalHandlePool *pool)
{
	CRUST_ASSERT(pool != CRUST_NULL);

	Crust_GenerationalHandle result;
	result.index = pool->used_tail;
	result.generation = 0;

	if (result.index != CRUST_USIZE_MAX)
		result.generation = pool->generations[result.index];

	return result;
}

CRUST_APIENTRY Crust_GenerationalHandle crustGenerationalHandlePoolNext(const Crust_GenerationalHandlePool *pool, Crust_GenerationalHandle handle)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(pool->nexts != CRUST_NULL);
	CRUST_ASSERT(pool->generations != CRUST_NULL);
	CRUST_ASSERT(crustGenerationalHandlePoolCheck(pool, handle) != 0);

	Crust_GenerationalHandle result;
	result.index = pool->nexts[handle.index];
	result.generation = 0;

	if (result.index != CRUST_USIZE_MAX)
		result.generation = pool->generations[result.index];

	return result;
}

CRUST_APIENTRY Crust_GenerationalHandle crustGenerationalHandlePoolPrev(const Crust_GenerationalHandlePool *pool, Crust_GenerationalHandle handle)
{
	CRUST_ASSERT(pool != CRUST_NULL);
	CRUST_ASSERT(pool->prevs != CRUST_NULL);
	CRUST_ASSERT(pool->generations != CRUST_NULL);
	CRUST_ASSERT(crustGenerationalHandlePoolCheck(pool, handle) != 0);

	Crust_GenerationalHandle result;
	result.index = pool->prevs[handle.index];
	result.generation = 0;

	if (result.index != CRUST_USIZE_MAX)
		result.generation = pool->generations[result.index];

	return result;
}
