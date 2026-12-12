#ifndef LABRARY_MAP_H_
#define LABRARY_MAP_H_

#include <stdio.h>

#define MAX_HASH_TABLE 20

struct HASH_NODE{
    unsigned int ID;
    void* data;
    struct HASH_NODE* next;
};

struct HASH_MAP{
    struct HASH_NODE* hash_table[MAX_HASH_TABLE];
    uint32_t size;
};

void map_init(struct HASH_MAP* map);
struct HASH_NODE* map_find(struct HASH_MAP* map, int ID);
void map_add(struct HASH_MAP* map, struct HASH_NODE* value);
void map_remove(struct HASH_MAP* map, unsigned int ID);

#endif