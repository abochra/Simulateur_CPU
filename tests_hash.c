#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hash.h"

int main() {

    // creation
    HashMap *map = hashmap_create();

    // insertion
    printf("Insertion de 'key1' : %d\n", hashmap_insert(map, "key1", "value1")); // 1 (succes)
    printf("Insertion de 'key2' : %d\n", hashmap_insert(map, "key2", "value2")); // 1 (succes)
    printf("Insertion de 'key1' (mise a jour) : %d\n", hashmap_insert(map, "key1", "value1_maj")); // 1 (mise a jour)
    
    // recuperation
    printf("Recuperation de 'key1' : %s\n", (char *)hashmap_get(map, "key1")); // value1_maj
    printf("Recuperation de 'key2' : %s\n", (char *)hashmap_get(map, "key2")); // value2
    printf("Recuperation de 'key3' (inexistante) : %s\n", (char *)hashmap_get(map, "key3")); // NULL
    
    // suppression
    printf("Suppression de 'key1' : %d\n", hashmap_remove(map, "key1")); // 1 (succes)
    printf("Recuperation de 'key1' apres suppression : %s\n", (char *)hashmap_get(map, "key1")); // NULL
    
    // destruction
    hashmap_destroy(map); printf("Table detruite.\n");

    // valgrind : ok 
    
    return 0;
}