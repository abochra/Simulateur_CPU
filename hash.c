#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "hash.h"

#define TOMBSTONE (( void *) -1)
#define TABLE_SIZE 128

unsigned long simple_hash(const char *str) {
    /*convertie une chaı̂ne de caractères en un indice dans la table de hachage
    */
    unsigned long nb = 0;
    for (int i = 0; i < len(str); i++) {
        nb += str[i];
    }
    return nb % TABLE_SIZE;
}

HashMap *hashmap_create(){
    HashMap *nv_hash = (HashMap *)malloc(sizeof(HashMap));
    nv_hash->size = TABLE_SIZE;
    nv_hash->table = (HashEntry *)malloc(nv_hash->size*sizeof(HashEntry));
    for (int i=0; i < nv_hash->size; i++){
        (nv_hash->table[i]).key = NULL;
        (nv_hash->table[i]).value = NULL;
    }
    return nv_hash;
}

int hashmap_remove(HashMap *map, const char *key){
    if (map == NULL){ 
        return 0;
    }
    HashEntry *tab = map->table;
    int taille = map->size;
    unsigned long index = simple_hash(key);
    if (strcmp(tab[index].key, key) == 0){
        free(tab[index]);
        tab[index] = TOMBSTONE;
        return 1;
    }else{
        for (int i= index; i < taille; i++){
            if (strcmp(tab[i].key, key) == 0){
                free(tab[i]);
                tab[i] = TOMBSTONE;
                return 1;
            }
        }
    }
    return 0;
}

int* hashmap_insert(HashMap *map, const char *key, void *value) {
    /* Insere un element dans la table de hashage */

}

void hashmap_destroy(HashMap *map){
    HashEntry *tab = map->table;
    int taille = map->size;
    for (int i=0; i < taille; i++){
        free(tab[i].key);
    }
    free(tab);
    free(map);
}