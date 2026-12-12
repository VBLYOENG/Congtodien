#include "freertos/FreeRTOS.h"
#include "heap.h"

void heap_init(HEAP *heap, COMPARE_FUNC func) {
    heap->compare = func;
    heap->size = 0;
}

void heap_up(HEAP *heap, int pos) {
    for(; pos>1 && heap->compare(heap->heap_pool[pos], heap->heap_pool[pos>>1]); pos>>=1 ) {
        HEAP_NODE temp = heap->heap_pool[pos>>1];
        heap->heap_pool[pos>>1] = heap->heap_pool[pos];
        heap->heap_pool[pos] = temp;
    }
}

void heap_down(HEAP *heap, int pos) {
    int child;
    while((child = pos<<1) <= heap->size) {
        if(child < heap->size && heap->compare(heap->heap_pool[child+1], heap->heap_pool[child]))
            child++;
        if(heap->compare(heap->heap_pool[child], heap->heap_pool[pos])) {
            HEAP_NODE temp = heap->heap_pool[pos];
            heap->heap_pool[pos] = heap->heap_pool[child];
            heap->heap_pool[child] = temp;
        } else {
            break;
        }
    }
}

void heap_remove(HEAP *heap, int pos) {
    heap->heap_pool[pos] = heap->heap_pool[heap->size];
    if(pos < heap->size) {
        heap_up(heap, pos);
        heap_down(heap, pos);
    }
    heap->size--;
}

void heap_push(HEAP *heap, HEAP_NODE value) {
    heap->heap_pool[++heap->size] = value;
    heap_up(heap, heap->size);
}

HEAP_NODE heap_pop(HEAP *heap) {
    HEAP_NODE value = heap->heap_pool[1];
    heap->heap_pool[1] = heap->heap_pool[heap->size--];
    heap_down(heap, 1);
    return value;
}