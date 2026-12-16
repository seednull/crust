#pragma once

#include "core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Crust_Deque_t
{
	void *memory;
	usize capacity;
	usize size;
	usize front;
} Crust_Deque;

CRUST_APIENTRY Crust_Deque crustDequeAttach(void *memory, usize capacity);
CRUST_APIENTRY void crustDequeReset(Crust_Deque *deque);
CRUST_APIENTRY void crustDequePushFront(Crust_Deque *deque, const void *data, usize size);
CRUST_APIENTRY void crustDequePeekFront(const Crust_Deque *deque, void *data, usize size);
CRUST_APIENTRY void crustDequePopFront(Crust_Deque *deque, void *data, usize size);
CRUST_APIENTRY void crustDequePushBack(Crust_Deque *deque, const void *data, usize size);
CRUST_APIENTRY void crustDequePeekBack(const Crust_Deque *deque, void *data, usize size);
CRUST_APIENTRY void crustDequePopBack(Crust_Deque *deque, void *data, usize size);

#ifdef __cplusplus
}
#endif
