#ifndef LABRARY_LIST_H_
#define LABRARY_LIST_H_
#include <stdio.h>

typedef struct _NodeList {
    void *next, *prev;
    void *data;
} NODE_LIST;

typedef struct _List {
    NODE_LIST head, tail;
    uint32_t size;
} LIST;

static void list_link(NODE_LIST *a, NODE_LIST *b);
void list_init(LIST *list);
void list_add_head(LIST *list, NODE_LIST *value);
void list_add_tail(LIST *list, NODE_LIST *value);
void list_remove(LIST *list, NODE_LIST *value);

#endif