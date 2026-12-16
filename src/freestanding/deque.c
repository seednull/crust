#include <crust/deque.h>
#include <crust/memory.h>

static usize crustDequeIndex(const Crust_Deque *deque, usize offset)
{
	usize remaining = deque->capacity - deque->front;
	return (offset < remaining) ? deque->front + offset : offset - remaining;
}

static void crustDequeWrite(Crust_Deque *deque, usize index, const void *data, usize size)
{
	usize first = crustMinUSize(size, deque->capacity - index);

	crustMemcpy((u8 *)deque->memory + index, data, first);
	if (first < size)
		crustMemcpy(deque->memory, (const u8 *)data + first, size - first);
}

static void crustDequeRead(const Crust_Deque *deque, usize index, void *data, usize size)
{
	usize first = crustMinUSize(size, deque->capacity - index);

	crustMemcpy(data, (const u8 *)deque->memory + index, first);
	if (first < size)
		crustMemcpy((u8 *)data + first, deque->memory, size - first);
}

CRUST_APIENTRY Crust_Deque crustDequeAttach(void *memory, usize capacity)
{
	CRUST_ASSERT(memory != CRUST_NULL);
	CRUST_ASSERT(capacity > 0);

	Crust_Deque result;
	result.memory = memory;
	result.capacity = capacity;
	result.size = 0;
	result.front = 0;

	return result;
}

CRUST_APIENTRY void crustDequeReset(Crust_Deque *deque)
{
	CRUST_ASSERT(deque != CRUST_NULL);
	CRUST_ASSERT(deque->memory != CRUST_NULL);

	deque->size = 0;
	deque->front = 0;
}

CRUST_APIENTRY void crustDequePushFront(Crust_Deque *deque, const void *data, usize size)
{
	CRUST_ASSERT(deque != CRUST_NULL);
	CRUST_ASSERT(deque->memory != CRUST_NULL);
	CRUST_ASSERT(size <= deque->capacity - deque->size);
	CRUST_ASSERT(data != CRUST_NULL);

	usize index = crustDequeIndex(deque, deque->capacity - size);
	crustDequeWrite(deque, index, data, size);

	deque->front = index;
	deque->size += size;
}

CRUST_APIENTRY void crustDequePeekFront(const Crust_Deque *deque, void *data, usize size)
{
	CRUST_ASSERT(deque != CRUST_NULL);
	CRUST_ASSERT(deque->memory != CRUST_NULL);
	CRUST_ASSERT(deque->size >= size);
	CRUST_ASSERT(data != CRUST_NULL);

	crustDequeRead(deque, deque->front, data, size);
}

CRUST_APIENTRY void crustDequePopFront(Crust_Deque *deque, void *data, usize size)
{
	crustDequePeekFront(deque, data, size);

	deque->front = crustDequeIndex(deque, size);
	deque->size -= size;
}

CRUST_APIENTRY void crustDequePushBack(Crust_Deque *deque, const void *data, usize size)
{
	CRUST_ASSERT(deque != CRUST_NULL);
	CRUST_ASSERT(deque->memory != CRUST_NULL);
	CRUST_ASSERT(size <= deque->capacity - deque->size);
	CRUST_ASSERT(data != CRUST_NULL);

	usize index = crustDequeIndex(deque, deque->size);
	crustDequeWrite(deque, index, data, size);

	deque->size += size;
}

CRUST_APIENTRY void crustDequePeekBack(const Crust_Deque *deque, void *data, usize size)
{
	CRUST_ASSERT(deque != CRUST_NULL);
	CRUST_ASSERT(deque->memory != CRUST_NULL);
	CRUST_ASSERT(deque->size >= size);
	CRUST_ASSERT(data != CRUST_NULL);

	usize index = crustDequeIndex(deque, deque->size - size);
	crustDequeRead(deque, index, data, size);
}

CRUST_APIENTRY void crustDequePopBack(Crust_Deque *deque, void *data, usize size)
{
	crustDequePeekBack(deque, data, size);

	deque->size -= size;
}
