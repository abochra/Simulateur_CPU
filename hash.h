#include <stdlib.h>
#include <stdio.h>

#define TOMBSTONE (( void *) -1)
#define TABLE SIZE = 128

typedef struct hashentry {
    char * key;
    void * value;
} HashEntry;

typedef struct hashmap {
    int size;
    HashEntry * table;
} HashMap;

unsigned long simple_hash(const char *str);

HashMap *hashmap_create();