#ifndef LABRARY_HEAP_H_
#define LABRARY_HEAP_H_

#define MAX_HEAP_SIZE 20
typedef void* HEAP_NODE;

typedef unsigned char (*COMPARE_FUNC) (HEAP_NODE* a, HEAP_NODE* b);

typedef struct _Heap {
    HEAP_NODE heap_pool[MAX_HEAP_SIZE];
    COMPARE_FUNC compare;
    size_t size;
} HEAP;

void heap_init(HEAP *heap, COMPARE_FUNC func);
void heap_up(HEAP *heap, int pos);
void heap_down(HEAP *heap, int pos);
void heap_remove(HEAP *heap, int pos);
void heap_push(HEAP *heap, HEAP_NODE value);
HEAP_NODE heap_pop(HEAP *heap);

#endif