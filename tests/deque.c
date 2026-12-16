#include "crust_test.h"

#include <string.h>

enum
{
	CAPACITY = 7,
	FUZZ_CAPACITY = 31,
	FUZZ_STEPS = 200000,
};

static int testWrapAround(void)
{
	u8 memory[CAPACITY];
	u8 data[CAPACITY] = { 0 };
	Crust_Deque deque = crustDequeAttach(memory, CAPACITY);

	crustDequePushBack(&deque, "abcde", 5);
	crustDequePopFront(&deque, data, 2);
	CRUST_TEST_CHECK(memcmp(data, "ab", 2) == 0);

	crustDequePushBack(&deque, "fghi", 4);
	crustDequePeekBack(&deque, data, 5);
	CRUST_TEST_CHECK(memcmp(data, "efghi", 5) == 0);
	CRUST_TEST_CHECK(deque.size == CAPACITY);

	crustDequePopBack(&deque, data, 4);
	CRUST_TEST_CHECK(memcmp(data, "fghi", 4) == 0);

	crustDequePushFront(&deque, "wxyz", 4);
	crustDequePeekFront(&deque, data, 5);
	CRUST_TEST_CHECK(memcmp(data, "wxyzc", 5) == 0);
	CRUST_TEST_CHECK(deque.size == CAPACITY);

	memset(data, 0, sizeof(data));
	crustDequePopFront(&deque, data, 3);
	CRUST_TEST_CHECK(memcmp(data, "wxy", 3) == 0);
	crustDequePopBack(&deque, data, 4);
	CRUST_TEST_CHECK(memcmp(data, "zcde", 4) == 0);
	CRUST_TEST_CHECK(deque.size == 0);
	return 0;
}

static int testFullCapacityAndReset(void)
{
	u8 memory[CAPACITY];
	u8 data[CAPACITY] = { 0 };
	Crust_Deque deque = crustDequeAttach(memory, CAPACITY);

	crustDequePushFront(&deque, "abcdefg", CAPACITY);
	CRUST_TEST_CHECK(deque.size == CAPACITY);
	crustDequePopFront(&deque, data, 2);
	crustDequePushBack(&deque, data, 2);
	crustDequePopBack(&deque, data, CAPACITY);
	CRUST_TEST_CHECK(memcmp(data, "cdefgab", CAPACITY) == 0);
	CRUST_TEST_CHECK(deque.size == 0);

	crustDequePushFront(&deque, "xyz", 3);
	crustDequeReset(&deque);
	CRUST_TEST_CHECK(deque.memory == memory);
	CRUST_TEST_CHECK(deque.capacity == CAPACITY);
	CRUST_TEST_CHECK(deque.size == 0);
	CRUST_TEST_CHECK(deque.front == 0);

	crustDequePushBack(&deque, "1234567", CAPACITY);
	crustDequePopFront(&deque, data, CAPACITY);
	CRUST_TEST_CHECK(memcmp(data, "1234567", CAPACITY) == 0);
	return 0;
}

static int testZeroSize(void)
{
	u8 memory = 0;
	u8 value = 42;
	Crust_Deque deque = crustDequeAttach(&memory, 1);

	crustDequePeekFront(&deque, &value, 0);
	crustDequePeekBack(&deque, &value, 0);
	crustDequePopFront(&deque, &value, 0);
	crustDequePopBack(&deque, &value, 0);
	CRUST_TEST_CHECK(deque.size == 0);
	CRUST_TEST_CHECK(value == 42);

	crustDequePushFront(&deque, &value, 1);
	value = 0;
	crustDequePushFront(&deque, &value, 0);
	crustDequePushBack(&deque, &value, 0);
	CRUST_TEST_CHECK(deque.size == 1);
	crustDequePopBack(&deque, &value, 1);
	CRUST_TEST_CHECK(value == 42);
	return 0;
}

static int testFuzz(void)
{
	u8 memory[FUZZ_CAPACITY];
	u8 model[FUZZ_CAPACITY];
	u8 data[FUZZ_CAPACITY];
	Crust_Deque deque = crustDequeAttach(memory, FUZZ_CAPACITY);
	usize used = 0;

	for (u32 step = 0; step < FUZZ_STEPS; ++step)
	{
		if (crustTestRandom() & 1)
		{
			usize size = crustTestRandom() % (FUZZ_CAPACITY - used + 1);
			for (usize i = 0; i < size; ++i)
				data[i] = (u8)(step + i);

			if (crustTestRandom() & 1)
			{
				crustDequePushFront(&deque, data, size);
				memmove(model + size, model, used);
				memcpy(model, data, size);
			}
			else
			{
				crustDequePushBack(&deque, data, size);
				memcpy(model + used, data, size);
			}
			used += size;
		}
		else
		{
			usize size = crustTestRandom() % (used + 1);
			used -= size;
			if (crustTestRandom() & 1)
			{
				crustDequePopFront(&deque, data, size);
				CRUST_TEST_REQUIRE(memcmp(data, model, size) == 0);
				memmove(model, model + size, used);
			}
			else
			{
				crustDequePopBack(&deque, data, size);
				CRUST_TEST_REQUIRE(memcmp(data, model + used, size) == 0);
			}
		}

		CRUST_TEST_REQUIRE(deque.size == used);
		usize peek = crustTestRandom() % (used + 1);
		crustDequePeekFront(&deque, data, peek);
		CRUST_TEST_REQUIRE(memcmp(data, model, peek) == 0);
		crustDequePeekBack(&deque, data, peek);
		CRUST_TEST_REQUIRE(memcmp(data, model + (used - peek), peek) == 0);
		CRUST_TEST_REQUIRE(deque.size == used);
	}

	return 0;
}

int main(void)
{
	CRUST_TEST_RUN(testWrapAround);
	CRUST_TEST_RUN(testFullCapacityAndReset);
	CRUST_TEST_RUN(testZeroSize);
	CRUST_TEST_RUN(testFuzz);

	return crustTestResult();
}
