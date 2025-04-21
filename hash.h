#ifndef HASH_H
#define HASH_H

#include <stdlib.h>
#include <stdio.h>

// Une entrée de la table de hachage
typedef struct hashentry {
    char * key;
    void * value;
} HashEntry;

// Table de hachage 
typedef struct hashmap {
    int size;
    HashEntry * table;
} HashMap;

unsigned long simple_hash(const char *str);

HashMap* hashmap_create();

int hashmap_insert(HashMap *map, const char *key, void *value);

void *hashmap_get(HashMap *map, const char *key);

int hashmap_remove(HashMap *map, const char *key);

void hashmap_destroy(HashMap *map);

void hashmap_destroy_alloc(HashMap *map, void (*free_val)(void *));

void print_hashmap(HashMap *map);

#endif