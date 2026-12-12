#include "map.h"


void map_init(struct HASH_MAP* map) {
    for (int i = 0; i < MAX_HASH_TABLE; i++) {
        map->hash_table[i] = NULL;
    }
}

struct HASH_NODE* map_find(struct HASH_MAP* map, int ID) {
    struct HASH_NODE* pos = map->hash_table[ID % MAX_HASH_TABLE];
    while (pos) {
        if (pos->ID == ID) {
            return pos;
        }
        pos = (struct HASH_NODE*)pos->next;
    }
    return NULL;
}

void map_add(struct HASH_MAP* map, struct HASH_NODE* value) {
    struct HASH_NODE* pos = map_find(map, value->ID);
    if (pos) return;
    unsigned int key = value->ID % MAX_HASH_TABLE;

    value->next = (struct HASH_NODE*)map->hash_table[key];
    map->hash_table[key] = value;
}

void map_remove(struct HASH_MAP* map, unsigned int ID) {
    struct HASH_NODE* pos = map->hash_table[ID % MAX_HASH_TABLE];
    if (pos->ID == ID) {
        map->hash_table[ID % MAX_HASH_TABLE] = (struct HASH_NODE*)pos->next;
        return;
    }
    while (pos->next) {
        struct HASH_NODE* pos2 = (struct HASH_NODE*)pos->next;
        if (pos2->ID == ID) {
            pos->next = pos2->next;
            return;
        }
        pos = (struct HASH_NODE*)pos->next;
    }
}