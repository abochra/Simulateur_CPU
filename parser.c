#include "parser.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Instruction *parse_data_instruction(const char *ligne, HashMap *memory_locations, int *adresse_courante){
    /* Analyse et stocke une ligne de la section .DATA d'un programme en pseudo-assembleur 
    */

    // Vérification des arguments de la fonction
    if (ligne == NULL){
        return NULL;
    }

    // Lecture de la ligne
    char mnemonic[256];
    char operand1[256];
    char operand2[256] = "";  // Initialisation car operand2 est optionnel donc il peut ne rien stocker
    sscanf(ligne, "%s %s %s", mnemonic, operand1, operand2);  // On récupère chaque élément

    // Allocation de la mémoire pour la nouvelle instruction
    Instruction *nv_instruction = (Instruction *)malloc(sizeof(Instruction));
    nv_instruction->mnemonic = strdup(mnemonic);
    nv_instruction->operand1 = strdup(operand1);
    if (strcmp(operand2, "") != 0){ // Car operand2 est optionnel dans l'instruction (voir sujet)
        nv_instruction->operand2 = strdup(operand2);
    }else{
        nv_instruction->operand2 = NULL;
    }

    // Comptage du nombre d'éléments associés à une adresse
    int cmp_elt = 1;
    char *c = operand2;
    while (*c != '\0'){
        if (*c == ','){
            cmp_elt++;
        }
        c++;
    }
    // Association de la variable mnemonic à son adresse séquentielle dans le dictionnaire memory_locations

    /* Un problème se pose à nous : comment savoir à quelle adresse on doit stocker notre variable ? 
    Nous n'avons pas accès aux éléments de la variable précédente donc on doit trouver une solution pour savoir quelle est l'adresse courante
    On a donc 2 solutions : prendre en argument l'adresse courante ou à chaque création d'une nouvelle instruction, on va stocker l'adresse courante dans le tableau memory_locations et donc on aura accès à l'adresse séquentielle dans laquelle stocker notre variable
    On va implémenter la 1ere solution */
    
    hashmap_insert(memory_locations, nv_instruction->mnemonic, (void *)(long)*adresse_courante);   // On insère la variable avec son adresse séquentielle dans le tableau memory_locations

    *adresse_courante += cmp_elt;   // On met à jour l'adresse_courante 

    return nv_instruction;
}

Instruction *parse_code_instruction(const char *ligne, HashMap *labels, int code_count) {
    /* Analyse et stocke une ligne de la section .CODE.
    */

    // Vérification des arguments de la fonction
    if (ligne == NULL) return NULL; 

    char *tmp= strdup(ligne);  // On crée une variable temporaire pour stocker notre ligne (pour ne pas travailler sur la ligne directement)
    char* mnemonic = NULL;
    char* operand1 = NULL;
    char* operand2 = NULL; // Facultative 

    if(strchr(tmp, ':') != NULL && strchr(tmp, '[') == NULL && strchr(tmp, ']') == NULL){  // Cherche si on retrouve un ":" dans la ligne et PAS de [] : c'est un label car sinon on se tromperait avec les adressage avec préfixe de segment explicite
        char *label = strtok(tmp, ":");  // Recupere le label et le stocke dans la variable label
        int ins = hashmap_insert(labels, label, (void *)(long)code_count); // On ajoute cette étiquette à labels
        if (ins == 0) printf("Non inserée: table pleine\n"); // Erreur d'insertion

        // On stocke chaque élément dans la variable qui lui correspond avec la fonction strtok qui cherche les délimiteurs qu'on lui met en paramètre (ici " " et ",")
        mnemonic = strdup(strtok(NULL, " "));
        operand1 = strtok(NULL, ",");
        if (operand1 && strcmp(operand1, "") != 0){   // Si operand1 existe bien, on alloue de la mémoire pour le stocker, sinon operand1 sera égal à NULL
            operand1 = strdup(operand1);
        }
        operand2 = strtok(NULL, ",");
        if (operand2 && strcmp(operand2, "") != 0){   // Si operand2 existe bien, on alloue de la mémoire pour le stocker, sinon operand2 sera égal à NULL
            operand2 = strdup(operand2);
        }
    }else{  // Si l'instruction ne contient pas de label
        mnemonic = strdup(strtok(tmp, " "));
        operand1 = strtok(NULL, ",");
        if (operand1 && strcmp(operand1, "") != 0){  // Si operand1 existe bien, on alloue de la mémoire pour le stocker, sinon operand1 sera égal à NULL
            operand1 = strdup(operand1);
        }
        operand2 = strtok(NULL, ",");
        if (operand2 && strcmp(operand2, "") != 0){  // Si operand2 existe bien, on alloue de la mémoire pour le stocker, sinon operand2 sera égal à NULL
            operand2 = strdup(operand2);
        }
    }
    free(tmp);  // On libère la mémoire utilisée pour stocker la ligne temporairement

    // On crée la nouvelle instruction
    Instruction *instr = (Instruction *)malloc(sizeof(Instruction));
    if (!instr) return NULL;
    instr->mnemonic = mnemonic;   
    instr->operand1 = operand1;
    instr->operand2 = operand2;

    return instr;
}


ParserResult *parse(const char *filename) {
    /* Analyse un fichier assembleur complet en identifiant les sections .DATA et .CODE, en traitant chaque ligne, construit une structure complète ParserResult qui contient tous les
    éléments extraits du fichier.
    On passe deux fois sur le fichier
    */

    // 1er passage dans le fichier
    FILE* f1 = fopen(filename, "r"); 
    if (!f1) {
        printf("erreur d'ouverture du fichier\n"); 
        return NULL; 
    }

    char ligne[256]; // Lecture de la ligne 
    int d = 0, c = 0; // data et code dans la ligne
    int  d_nb = 0, c_nb = 0; // Nombre de data et code en tout

    // Parcours de chaque ligne pour compter le nombre de c et d (pour allouer)
    while (fgets(ligne, sizeof(ligne), f1)) { 
        if (strncmp(ligne, ".DATA", 5) == 0) {
            d = 1;
        }
        else if (strncmp(ligne, ".CODE", 5) == 0) {
            c = 1; 
        }
        if (d != 0) d_nb++; 
        if (c != 0) c_nb++; 
    }
    fclose(f1); 

    // Allocations 
    ParserResult* PR = (ParserResult *)malloc(sizeof(ParserResult));
    PR->data_instructions = malloc(d_nb * sizeof(Instruction *));
    PR->code_instructions = malloc(c_nb * sizeof(Instruction *));

    PR->data_count = 0; PR->code_count = 0;
    PR->labels = hashmap_create(100); // Allocation aléatoire de taille 100
    PR->memory_locations = hashmap_create(100);

    // 2e passage dans le fichier
    FILE* f2 = fopen(filename, "r"); 
    if (!f2) {
        printf("erreur d'ouverture du fichier\n"); 
        free(PR); 
        return NULL; 
    }

    int ad_cour = 0; // Addresse courante 
    int code_ligne_cour = 0; // On est au debut

    fgets(ligne, sizeof(ligne), f2);
    if (strncmp(ligne, ".DATA", 5) == 0) {
        while(fgets(ligne, sizeof(ligne), f2) && strncmp(ligne, ".CODE", 5) != 0){
            Instruction *instr = parse_data_instruction(ligne, PR->memory_locations, &ad_cour);
            PR->data_instructions[PR->data_count++] = instr;
        }
    }
    if (strncmp(ligne, ".CODE", 5) == 0){
        while(fgets(ligne, sizeof(ligne), f2)){
            Instruction *instr = parse_code_instruction(ligne, PR->labels, code_ligne_cour);
            PR->code_instructions[PR->code_count++] = instr;
            code_ligne_cour++;
        }
    }
    fclose(f2); 

    return PR; 
}

void free_instruction(Instruction *instr){  //Fonction auxiliaire ajoutée
    /* Libération d'une instruction
    */

    if (instr) {
        free(instr->mnemonic);
        free(instr->operand1);
        if (instr->operand2) {
            free(instr->operand2);
        }
        free(instr);
    }
}

void free_parser_PR(ParserResult *PR){
    /* Libération d'un élément de type ParserResult
    */

    // Vérification des arguments de la fonction
    if (PR == NULL){
        return;
    }
    if (PR->code_instructions != NULL) {
        // Libération du tableau de code_instructions
        for (int i = 0; i < PR->code_count; i++){
            if (PR->code_instructions[i] != NULL){
                free_instruction(PR->code_instructions[i]);
            }
        }
        free(PR->code_instructions);
    }

    if (PR->data_instructions != NULL) {
        // Libération du tableau de data_instructions
        for (int i = 0; i < PR->data_count; i++){
            if (PR->data_instructions[i] != NULL){
                free_instruction(PR->data_instructions[i]);
            }
        }
        free(PR->data_instructions);
    }
    if (PR->labels != NULL){
        // Libération de la table de hachage des labels
        hashmap_destroy(PR->labels);
    }
    if (PR->memory_locations != NULL){
        // Libération de la table de hachage associant les noms de variables à leur adresse séquentielle
        hashmap_destroy(PR->memory_locations);
    } 

    // Libération du ParserResult
    free(PR);
}
