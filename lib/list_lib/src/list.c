#include <stdio.h>
#include "list.h"

static void list_link(NODE_LIST *a, NODE_LIST *b) {
    a->next = b;
    b->prev = a;
}

void list_init(LIST *list) {
    list->size = 0;
    list_link(&list->head, &list->tail);
}

void list_add_head(LIST *list, NODE_LIST *value) {
    list_link(value, list->head.next);
    list_link(&list->head, value);
    list->size++;
}

void list_add_tail(LIST *list, NODE_LIST *value) {
    list_link(list->tail.prev, value);
    list_link(value, &list->tail);
    list->size++;
}

void list_remove(LIST *list, NODE_LIST *value) {
    if(value->next != NULL && value->prev != NULL) {
      list_link(value->prev, value->next);
      list->size--;
    }
}