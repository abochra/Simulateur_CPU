#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hash.h"

int main() {
    // creation
    HashMap *map = hashmap_create();
    // insertion
    printf("Insertion de 'key1' : %d\n", hashmap_insert(map, "key1", "value1")); // 1 (succès)
    printf("Insertion de 'key2' : %d\n", hashmap_insert(map, "key2", "value2")); // 1 (succès)
    printf("Insertion de 'key1' (mise à jour) : %d\n", hashmap_insert(map, "key1", "value1_updated")); // 1 (mise à jour)
    /*// recuperation
    printf("Récupération de 'key1' : %s\n", (char *)hashmap_get(map, "key1")); // 
    printf("Récupération de 'key2' : %s\n", (char *)hashmap_get(map, "key2")); // 
    printf("Récupération de 'key3' (inexistante) : %s\n", (char *)hashmap_get(map, "key3")); // NULL
*/
    // suppression
    printf("Suppression de 'key1' : %d\n", hashmap_remove(map, "key1")); // 1 (succès)
    printf("Récupération de 'key1' après suppression : %s\n", (char *)hashmap_get(map, "key1")); // NULL
    // destruction
    hashmap_destroy(map); printf("Table détruite.\n");

    return 0;
}