#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "hash.h"

#define TOMBSTONE (( void *) - 1)
#define TABLE_SIZE 128

unsigned long simple_hash(const char *str) {
    /* Convertit une chaine de caracteres en un indice dans la table de hachage
    repartit les paires cle-valeur de maniere uniforme dans la table
    (minimiser risques de collisions)
    */
    unsigned long nb = 0;
    int longueur = strlen(str);
    for (int i = 0; i < longueur; i++) {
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
    nv_hash->table = (HashEntry *)malloc(nv_hash->size * sizeof(HashEntry));
    if (nv_hash->table == NULL) {
        printf("Erreur allocation"); free(nv_hash); return NULL;
    }

    for (int i = 0; i < nv_hash->size; i++){  // On initialise chaque case du tableau a NULL
        (nv_hash->table[i]).key = NULL;
        (nv_hash->table[i]).value = NULL;
    }

    return nv_hash;
}

/* NULL : emplacement n'a jamais ete utilise, on peut utiliser lors insert
TOMBSTONE : cle a ete supprimee de cet emplacement, mais d'autres cles 
peuvent encore etre presentes plus loin dans la chaine de probing */

int hashmap_insert(HashMap *map, const char *key, void *value) {
    /* Inserer une nouvelle paire cle/valeur dans une table de hachage
    ou met a jour la valeur associee a une cle deja la 
    retourne 1 si succes et 0 sinon (pleine)
    */
    if (map == NULL || key == NULL) return 0;  // Err : map ou cle  NULL
    unsigned long ind = simple_hash(key); // indice pour placer la paire cle-valeur dans la table de hachage
    int deb = ind; // indice de commencement (pour ne pas revenir aux indices deja vus)

    while (map->table[ind].key != NULL && map->table[ind].key != TOMBSTONE) {
        // recherche position libre ou TOMBSTONE
        if (strcmp(map->table[ind].key, key) == 0) {
            free(map->table[ind].key); // Libérer l'ancienne clé
            map->table[ind].key = strdup(key);
            map->table[ind].value = value; // mAj de la valeur si la meme cle
            return 1;
        }
        ind = (ind + 1) % TABLE_SIZE;
        if (ind == deb) return 0; // la table est pleine : on a vu tous les indices
    }

    // nouvelle entree dans la table de hachage
    map->table[ind].key = strdup(key);
    map->table[ind].value = value;
    return 1;
}

void *hashmap_get(HashMap *map, const char *key){
    /*Recupere un element a partir de sa cle*/
    if (map == NULL || key == NULL) return NULL; // Erreur : map NULL ou key NULL
    HashEntry *tab = map->table;
    int index = simple_hash(key);
    int debut_du_parcours = index;  // on cree une variable qui va contenir le debut du parcours (on fait un parcours entier de la table de hachage seulement)

    while (tab[index].key != NULL){
        if (tab[index].key != TOMBSTONE && strcmp(tab[index].key, key) == 0){  //Nos cles correspondent
            return tab[index].value; // ok trouve
        }
        index = (index + 1) % TABLE_SIZE; 
        if (index == debut_du_parcours) break; // on a ft un tour complet on s'arrete
    }

    return NULL;  // Cle non trouvee
}

int hashmap_remove(HashMap *map, const char *key){
    /*On supprime l'element de cle key et on le remplace par TOMBSTONE (equivalent a NULL)*/
    if (map == NULL || key == NULL){ // Erreur : map NULL ou key NULL
        return 0;
    }
    HashEntry *tab = map->table;
    unsigned long index = simple_hash(key);
    int deb = index; // debut du parcours 

    while (tab[index].key != NULL){ 
        if (tab[index].key != TOMBSTONE && strcmp(tab[index].key, key) == 0){ 
            free(tab[index].key); // on lib la cle 
            //free(tab[index].value); // on libere aussi la valeur ? 
            tab[index].key = TOMBSTONE; // indique que c suppr 
            tab[index].value = NULL;
            return 1; // ok
        }
        index = (index + 1) % TABLE_SIZE;
        if (index == deb) break; // on a ft un tour complet on s'arrete
    }
    return 0;
}

void hashmap_destroy(HashMap *map){
    /* liberer toute la memoire allouee a la table de hachage.*/
    if (map == NULL) return; // err : si map NULL
    HashEntry *tab = map->table;
    if (tab == NULL) { // err : si tab NULL
        //free(tab);
        return;
    }

    for (int i = 0; i < TABLE_SIZE; i++) {
        if (tab[i].key != NULL && tab[i].key != TOMBSTONE) {
            free(tab[i].key); // libere la cle 
            if (tab[i].value != NULL) {
                tab[i].value = NULL;  // Libérer la valeur
            }
        }
    }

    // en faisant free(tab[i].key); on ne s'assure pas si il est NULL ou TOMBSTONE (erreur seg)
    free(tab);
    free(map);
}

void hashmap_destroy_alloc(HashMap *map, void (*free_val)(void *)){
    if (map == NULL) return;
    HashEntry *tab = map->table;
    if (tab == NULL) return;
    if (free_val == NULL) return hashmap_destroy(map);

    for (int i = 0; i < TABLE_SIZE; i++) {
        if (tab[i].key != NULL && tab[i].key != TOMBSTONE) {
            free(tab[i].key);
            if (tab[i].value != NULL) {
                free_val(tab[i].value);
            }
        }
    }
    free(tab);
    free(map);

}


void print_hashmap(HashMap *map) {   // Fonction d'affichage de la HashMap
    if (map == NULL || map->table == NULL) {
        printf("Erreur: HashMap est NULL ou table est vide.\n");
        return;
    }

    printf("Affichage des entrées dans la HashMap:\n");

    for (int i = 0; i < map->size; i++) {
        if (map->table[i].key != NULL) {
            printf("Clé: %s, Valeur: %d\n", map->table[i].key, *(int *)map->table[i].value); //Fonctionne seulement pour les tables de hachage avec des valeurs entières !!!
        }
    }
}