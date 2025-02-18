#include <stdlib.h>
#include <stdio.h>



typedef struct hashentry {
    char * key;
    void * value;
} HashEntry;

typedef struct hashmap {
    int size;
    HashEntry * table;
} HashMap;

unsigned long simple_hash(const char *str);

HashMap* hashmap_create();

int* hashmap_insert(HashMap *map, const char *key, void *value);