#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "hash.h"

#define TOMBSTONE (( void *) -1)
#define TABLE_SIZE 128

unsigned long simple_hash(const char *str) {
    /* Convertie une chaı̂ne de caractères en un indice dans la table de hachage
    répartie les paires clé-valeur de manière uniforme dans la table
    (minimiser risques de collisions)
    */
    unsigned long nb = 0;

    for (int i = 0; i < strlen(str); i++) {
        nb += str[i];
    }

    return nb % TABLE_SIZE;
}

HashMap *hashmap_create(){
    /*Initialise un hashmap*/
    HashMap *nv_hash = (HashMap *)malloc(sizeof(HashMap));
    if (nv_hash == NULL) {
        printf("Erreur allocation"); return NULL;
    }

    nv_hash->size = TABLE_SIZE;
    nv_hash->table = (HashEntry *)malloc(nv_hash->size*sizeof(HashEntry));

    for (int i=0; i < nv_hash->size; i++){  //On initialise chaque case du tableau à NULL
        (nv_hash->table[i]).key = NULL;
        (nv_hash->table[i]).value = NULL;
    }

    return nv_hash;
}

/* NULL : emplacement n'a jamais été utilisé, on pt utiliser lors insert
TOMBSTONE : clé a été supprimée de cet emplacement, mais d'autres clés 
peuvent encore être présentes plus loin dans la chaîne de probing */

int hashmap_insert(HashMap *map, const char *key, void *value) {
    /* Insérer une nouvelle paire clé/valeur dans une table de hachage
    ou met à jour la valeur associée à une clé deja là 
    retourne 1 si succes et 0 sinon (pleine)
    */
    if (map == NULL) return 0;  // Err : map NULL
    unsigned long ind = simple_hash(key); // indice pour placer la paire clé-valeur dans la table de hachage
    int deb = ind; // indice de commencement (pour ne pas revenir aux indices deja vu)

    while (map->table[ind].key != NULL && map->table[ind].key != TOMBSTONE) {
        // recherche position libre ou TOMBSTONE
        if (strcmp(map->table[ind].key, key) == 0) {
            map->table[ind].value = value; // mAj de la valeur si la meme cle
            return 1;
        }
        ind = (ind + 1) % TABLE_SIZE;
        if (ind == deb) return 0; // la table est pleine : on a vu ts les indices
    }

    // nouvelle entree dans la table de hashg
    map->table[ind].key = strdup(key);
    map->table[ind].value = value;
    map->size ++;

    return 1;
}

void *hashmap_get(HashMap *map, const char *key){
    /*Récupère un élément à partir de sa clé*/
    if (map == NULL) return NULL; // Err : map NULL
    unsigned long ind = simple_hash(key);
    unsigned long deb = ind;
    HashEntry *tab = map->table;
    int index=simple_hash(key);
    int debut_du_parcours=index;  //on crée une variable qui va contenir le debut du parcours (on fait un parcours entier de la table de hachage seulement)

    while (tab[index].key != NULL && tab[index].key != TOMBSTONE && index != debut_du_parcours){
        if (strcmp(tab[index].key, key) == 0){  //Nos clés correspondent
            return tab[index].value;
        }
        index = (index + 1) % TABLE_SIZE; //on incrémente notre index et si jamais notre index dépasse notre taille de tableau, on revient au début
    }

    return NULL;  // Cle non trouvee
}


int hashmap_remove(HashMap *map, const char *key){
    /*On supprime l'élément de clé key et on le remplace par TOMBSTONE (équivalent à NULL)*/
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


void hashmap_destroy(HashMap *map){
    HashEntry *tab = map->table;
    int taille = map->size;
    for (int i=0; i < taille; i++){
        free(tab[i].key);
    }
    free(tab);
    free(map);
}