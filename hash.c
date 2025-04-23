#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "hash.h"

#define TABLE_SIZE 128 // Taille fixe de la table de hachage

#define TOMBSTONE (( void *) - 1) // Elément spécial qui remplace un élément supprimé, permet de continuer la recherche

unsigned long simple_hash(const char *str) {
    /*  Convertit une chaine de caracteres en un indice dans la table de hachage
        repartit les paires cle-valeur de maniere uniforme dans la table (minimiser risques de collisions)
    */
    unsigned long nb = 0;
    int longueur = strlen(str);
    for (int i = 0; i < longueur; i++) {
        nb += str[i];
    }

    return nb % TABLE_SIZE;
}

HashMap *hashmap_create(){
    /* Initialise un hashmap
    */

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

int hashmap_insert(HashMap *map, const char *key, void *value) {
    /*  Inserer une nouvelle paire cle/valeur dans une table de hachage ou met a jour la valeur associee a une cle deja là
        retourne 1 si succes et 0 sinon (pleine)
    */

    // Vérification des arguments de la fonction
    if (map == NULL || key == NULL) return 0;

    unsigned long ind = simple_hash(key); // Indice pour placer la paire cle-valeur dans la table de hachage
    int deb = ind; // Indice de commencement (pour ne pas revenir aux indices deja vus)

    while (map->table[ind].key != NULL && map->table[ind].key != TOMBSTONE) { // Recherche position libre ou TOMBSTONE
        if (strcmp(map->table[ind].key, key) == 0) { // Si la clé existe déjà, on libère l'ancienne clé et on met à jour la valeur
            free(map->table[ind].key); 
            map->table[ind].key = strdup(key);
            map->table[ind].value = value; 
            return 1;
        }
        ind = (ind + 1) % TABLE_SIZE;
        if (ind == deb) return 0; // La table est pleine : on a vu tous les indices
    }

    // Nouvelle entree dans la table de hachage
    map->table[ind].key = strdup(key);
    map->table[ind].value = value;
    return 1;
}

void *hashmap_get(HashMap *map, const char *key){
    /* Récupere un element a partir de sa cle
    */

    // Vérification des arguments de la fonction
    if (map == NULL || key == NULL) return NULL;

    HashEntry *tab = map->table;
    int index = simple_hash(key);
    int debut_du_parcours = index;  // Debut du parcours (on fait un parcours entier de la table de hachage seulement)

    while (tab[index].key != NULL){
        if (tab[index].key != TOMBSTONE && strcmp(tab[index].key, key) == 0){  // Nos clés correspondent
            return tab[index].value; // ok trouve
        }
        index = (index + 1) % TABLE_SIZE; 
        if (index == debut_du_parcours) break; // On a fait un tour complet on s'arrete
    }

    return NULL;  // Clé non trouvée
}

int hashmap_remove(HashMap *map, const char *key){
    /* On supprime l'element de cle key et on le remplace par TOMBSTONE
    */

    // Vérification des arguments de la fonction
    if (map == NULL || key == NULL){
        return 0;
    }

    HashEntry *tab = map->table;
    
    unsigned long index = simple_hash(key);
    int deb = index; // Debut du parcours 

    while (tab[index].key != NULL){ 
        if (tab[index].key != TOMBSTONE && strcmp(tab[index].key, key) == 0){ 
            free(tab[index].key); // On libère la cle 
            tab[index].key = TOMBSTONE; // Indique que c'est supprimé
            tab[index].value = NULL;
            return 1; // ok
        }
        index = (index + 1) % TABLE_SIZE;
        if (index == deb) break; // On a fait un tour complet, on s'arrete
    }
    return 0;
}

void hashmap_destroy(HashMap *map){
    /* Liberer toute la memoire allouee a la table de hachage.
    */

    // Vérification des arguments de la fonction
    if (map == NULL) return; 

    HashEntry *tab = map->table;
    if (tab == NULL) { // Erreur si tab NULL
        return;
    }

    for (int i = 0; i < TABLE_SIZE; i++) {
        if (tab[i].key != NULL && tab[i].key != TOMBSTONE) {
            free(tab[i].key); // Libere la clé
            if (tab[i].value != NULL) {
                tab[i].value = NULL;  // Libérer la valeur
            }
        }
    }

    // En faisant free(tab[i].key); on ne s'assure pas si il est NULL ou TOMBSTONE (erreur seg)
    free(tab);
    free(map);
}


/*----------------------------Ajouts-----------------------------------------------------*/
void hashmap_destroy_alloc(HashMap *map, void (*free_val)(void *)){
    /* Libère toute la mémoire allouée à une table de hachage en libérant les valeurs avec une fonction free_val 
    */

    // Vérification des arguments de la fonction
    if (map == NULL) return;
    HashEntry *tab = map->table;
    if (tab == NULL) return;
    if (free_val == NULL) return hashmap_destroy(map);

    for (int i = 0; i < TABLE_SIZE; i++) {  // Parcours de la table de hachage
        if (tab[i].key != NULL && tab[i].key != TOMBSTONE) {
            free(tab[i].key);
            if (tab[i].value != NULL) {
                free_val(tab[i].value);   // On libère la valeur avec la fonction free_val
            }
        }
    }
    free(tab);
    free(map);

}

void print_hashmap(HashMap *map) {   
    /* Fonction d'affichage de la HashMap ayant des valeurs entières 
    */

    // Vérification des arguments de la fonction
    if (map == NULL || map->table == NULL) {
        printf("Erreur: HashMap est NULL ou table est vide.\n");
        return;
    }

    printf("Affichage des entrées dans la HashMap:\n");

    for (int i = 0; i < map->size; i++) {
        if (map->table[i].key != NULL) {
            printf("Clé: %s, Valeur: %d\n", map->table[i].key, *(int *)map->table[i].value); 
        }
    }
}