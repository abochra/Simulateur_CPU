#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <regex.h>
#include "cpu.h"

CPU *cpu_init(int memory_size){
    /* Initialisation d'un CPU avec tous ses composants
    */
    CPU *new_cpu = (CPU *)malloc(sizeof(CPU));  //Allocation dynamique d'une structure CPU
    new_cpu->memory_handler = memory_init(memory_size);  //Initialisation du gestionnaire de memoire de taille memory_size
    if (!new_cpu->memory_handler){
        free(new_cpu);
        return NULL;
    } 

    // Création d'une table de hachage contenant les registres généraux 
    new_cpu->context = hashmap_create();
    if (!new_cpu->context){
        free(new_cpu->memory_handler);
        free(new_cpu);
        return NULL;
    }

    // Allocation des valeurs des registres
    int *ax = (int *)malloc(sizeof(int));
    int *bx = (int *)malloc(sizeof(int));
    int *cx = (int *)malloc(sizeof(int));
    int *dx = (int *)malloc(sizeof(int));
    int *ip = (int *)malloc(sizeof(int));
    int *zf = (int *)malloc(sizeof(int));
    int *sf = (int *)malloc(sizeof(int));
    int *sp = (int *)malloc(sizeof(int));
    int *bp = (int *)malloc(sizeof(int));
    int *es = (int *)malloc(sizeof(int));

    // Initialisation des valeurs des registres
    *ax = 0;
    *bx = 0;
    *cx = 0;
    *dx = 0;
    *ip = 0;
    *zf = 0;
    *sf = 0;
    *sp = 0;
    *bp = 0;
    *es = - 1;

    // Insertion des valeurs des registres 
    hashmap_insert(new_cpu->context, "AX", ax);
    hashmap_insert(new_cpu->context, "BX", bx);
    hashmap_insert(new_cpu->context, "CX", cx);
    hashmap_insert(new_cpu->context, "DX", dx);
    hashmap_insert(new_cpu->context, "IP", ip);
    hashmap_insert(new_cpu->context, "ZF", zf);
    hashmap_insert(new_cpu->context, "SF", sf);
    hashmap_insert(new_cpu->context, "SP", sp);
    hashmap_insert(new_cpu->context, "BP", bp);
    hashmap_insert(new_cpu->context, "ES", es);

    // Création d'une table de hachage contenant les valeurs immédiates
    new_cpu->constant_pool = hashmap_create();

    // Initialisation du stack segment
    int stack_size = 128;
    int start = memory_size - stack_size;
    
    create_segment(new_cpu->memory_handler, "SS", start, stack_size);

    *sp = start + stack_size - 1;  // SP pointe vers la dernière adresse valide de la pile
    *bp = start;  // BP pointe vers le bas de la pile (adresse la plus basse)

    return new_cpu;
}

void cpu_destroy(CPU *cpu){
    /* Destruction du CPU et de ses composants
    */
    if (cpu == NULL){ 
        return;
    }

    //Liberation de la table de hachage context
    if (cpu->context != NULL){
        hashmap_destroy_alloc(cpu->context, free);
    }

    if (cpu->memory_handler != NULL){
        //Liberation du tableau de pointeurs du gestionnaire de memoire
        Segment *segment_cs = hashmap_get(cpu->memory_handler->allocated, "CS");   // Aller chercher le segment CS dans la table de hachage allocated
        if (cpu->memory_handler->memory != NULL){
            for (int i = 0; i < cpu->memory_handler->total_size; i++) {
                if (cpu->memory_handler->memory[i] != NULL) {
                    if (segment_cs && i >= segment_cs->start && i < segment_cs->start + segment_cs->size) {  // Est-ce que l'adresse i est dans le segment CS ?
                        //C'est une instruction à libérer 
                        Instruction *instr = cpu->memory_handler->memory[i];
                        free_instruction(instr);
                    } else {
                        //Sinon, on le libère normalement avec un free
                        free(cpu->memory_handler->memory[i]);
                    }
                }
            }
            free(cpu->memory_handler->memory);
        }

        //Liberation de la liste chainée des segments de memoire libre du gestionnaire de memoire
        Segment *liste_segments_cpu = cpu->memory_handler->free_list;
        while (liste_segments_cpu != NULL){
            Segment *tmp = liste_segments_cpu->next;
            free(liste_segments_cpu);
            liste_segments_cpu = tmp;
        }

        //Liberation de la table de hachage du gestionnaire de memoire
        if (cpu->memory_handler->allocated != NULL){
            hashmap_destroy_alloc(cpu->memory_handler->allocated, free);
        }
        
        //Liberation du gestionnaire de memoire du cpu
        free(cpu->memory_handler);
    }

    //Liberation de la table de hachage constant_pool
    if (cpu->constant_pool != NULL){
        hashmap_destroy_alloc(cpu->constant_pool, free);
    }

    //Liberation du cpu
    free(cpu);
}

void* store(MemoryHandler *handler, const char *segment_name, int pos, void *data){
    /* Stocke une donnée data à la position pos de segment_name
    */

    // On vérifie les arguments de la fonction
    if (!handler || !segment_name || !data){
        return NULL;
    }

    // On vérifie que segment_name est bien un segment alloué dans la table de hachage allocated du handler
    Segment *segment = (Segment *)hashmap_get(handler->allocated, segment_name);
    if (!segment){   // Si le segment n'existe pas 
        printf("Le segment %s n'existe pas\n", segment_name);
        return NULL;
    }

    // On vérifie que pos ne dépasse pas la taille du segment
    if (pos >= segment->size){
        printf("Position %d dépasse la taille du segment %s\n", pos, segment_name);
        return NULL;
    }

    // Toutes les vérifications sont faites, on peut stocker la donnée dans le champ memory du handler
    
    // On calcule la bonne position
    int bonne_position = pos + segment->start;

    // On le stocke dans le tableau de pointeurs memory du handler
    handler->memory[bonne_position] = data;

    return handler->memory[bonne_position];
}

void* load(MemoryHandler *handler, const char *segment_name, int pos){
    /* Récupère la donnée stockée à la position pos dans le segment segment_name
    */

    //On vérifie les arguments de la fonction
    if (!handler || !segment_name){
        return NULL;
    }

    // On vérifie que segment_name est bien dans la table de hachage allocated du handler
    Segment *segment = (Segment *)hashmap_get(handler->allocated, segment_name);

    if (!segment){   // Si le segment ne se trouve pas dans la table de hachage 
        printf("Le segment %s non trouvé\n", segment_name);
        return NULL;
    }

    // On vérifie que pos ne dépasse pas la taille du segment
    if (pos >= segment->size){
        printf("Position %d dépasse la taille du segment %s\n", pos, segment_name);
        return NULL;
    }

    return handler->memory[segment->start + pos];  // Retourne la donnée stockée à la position réelle c'est à dire là ou le segment commence plus la position du segment
}

void allocate_variables(CPU *cpu, Instruction** data_instructions, int data_count){
    /* Alloue dynamiquement le segment de données en fonction des déclarations récupérées par le parser
    */

    // On vérifie les arguments de la fonction
    if (!cpu || !data_instructions || !cpu->memory_handler){
        return;
    }
    MemoryHandler *handler = cpu->memory_handler;

    // Calcul de l'espace nécessaire au stockage des variables
    int taille = 0;
    for (int i = 0; i < data_count; i++){
        char *values = data_instructions[i]->operand2;  // Liste des valeurs de operand2
        int nb_elt = 1;  // Nombre d'éléments (1 par défaut)

        // Compter les éléments
        for (char *p = values; *p; p++) {
            if (*p == ',') nb_elt++;
        }

        taille += nb_elt;
    }

    // Déclaration d'un segment DS dans le memory handler
    if (create_segment(handler, "DS", 0, taille) == 0){
        printf("Déclaration du segment a échoué\n");
        return;
    }

    // Remplissage du segment de données avec les valeurs déclarées dans la section .DATA
    int position = 0; // Position pour placer les pointeurs dans le tableau memory
    for (int i = 0; i < data_count; i++){
        char *valeur = strtok(data_instructions[i]->operand2, ",");
        while (valeur){
            int* pointeur_valeur = malloc(sizeof(int));
            *pointeur_valeur = atoi(valeur);
            handler->memory[position] = pointeur_valeur;
            position++;
            valeur = strtok(NULL, ",");
        }
    }

}

void print_data_segment(CPU *cpu){
    /* Affichage du contenu du segment de données
    */

    // Vérification des arguments
    if (!cpu || !cpu->memory_handler || !cpu->memory_handler->allocated){
        printf("Le CPU ou le gestionnaire de mémoire est vide : rien à afficher\n");
        return;
    }
    // Récupération du segment DS dans la table de hachage des segments alloués
    Segment *ds_segment = (Segment*) hashmap_get(cpu->memory_handler->allocated, "DS");

    if (!ds_segment) {
        printf("Le segment de données DS n'existe pas.\n");
        return;
    }
    
    // Affichage du contenu du segment de données DS
    int debut_segment = ds_segment->start;
    int taille_segment = ds_segment->size;
    MemoryHandler *handler = cpu->memory_handler;
    printf("=== CONTENU DU SEGMENT DE DONNÉES (DS) ===\n");
    printf("Adresse de départ : %d\n", debut_segment);
    printf("Taille : %d\n", taille_segment);
    printf("Contenu :\n");

    for (int i = 0; i < taille_segment; i++) {   // Parcours sur le tableau de pointeurs memory
        int *ptr = handler->memory[debut_segment + i];
        if (ptr != NULL) {                       // Si la case contient un pointeur, on l'affiche
            printf(" [%d] => %d\n", debut_segment + i, *ptr);
        } else {
            printf(" [%d] => NULL\n", debut_segment + i);
        }
    }

    printf("==========================================\n");
}

/*------------------------------------------------------------------------------------------------------*/

int matches(const char *pattern, const char *string){
    regex_t regex;
    int result = regcomp(&regex, pattern, REG_EXTENDED);
    if (result){
        fprintf(stderr, "Regex compilation failed for pattern : %s\n", pattern);
        return 0;
    }
    result = regexec(&regex, string, 0, NULL, 0);
    regfree(&regex);
    return result == 0;
}

void *immediate_addressing(CPU *cpu, const char *operand){
    /* Traitement de l'adressage immédiat
    */

    // Vérification que l'opérande correspond à l'adressage immédiat (=> valeur numérique)
    int verif = matches("^[0-9]+$", operand);

    if (!verif){  // Si elle ne correspond pas 
        printf("L'opérande %s ne correspond pas au mode de l'adressage immédiat\n", operand);
        return NULL;
    }else{
        // On vérifie que la valeur operand n'est pas déjà dans le constant pool
        void *presence = hashmap_get(cpu->constant_pool, operand);
        if (presence == NULL){
            int val = atoi(operand);
            int *alloue = (int *)malloc(sizeof(int));
            *alloue = val;
            hashmap_insert(cpu->constant_pool, operand, alloue);
            return alloue;
        }else{
            printf("L'operande %s est déjà dans le constant pool du CPU\n", operand);
            return hashmap_get(cpu->constant_pool, operand);
        }
    }
}

void *register_addressing(CPU *cpu, const char *operand) {
    /* Traitement de l'addressage par registre "AX", "BX"…) 
    */

    // Vérifier si l’opérande est un nom de registre valide (regex)
    int verif = matches("^[A-Z]{2}$", operand);

    if (!verif) {
        printf("L'opérande %s ne correspond pas au mode de l'adressage par registre \n", operand);
        return NULL;
    }
    else {
        //Vérifier que ce registre est bien présent dans CPU (context)
        void *presence = hashmap_get(cpu->context, operand);

        if (!presence) {
            printf("Le registre %s n'existe pas dans le contexte du CPU\n", operand);
            return NULL;
        }
        else {
            return presence; 
        }
    }

}

void *memory_direct_addressing(CPU *cpu, const char *operand) {
    /* Traitement de l'adressage direct
    */

    // Vérifier si l'operand est de type [nombre]
    int verif = matches("^\\[[0-9]+\\]$", operand); 

    if (!verif) {
        printf("L'opérande %s ne correspond pas au mode de l'adressage direct \n", operand);
        return NULL;
    }

    else {
        // Extraire le nombre (qui est une adresse) depuis l’operand
            // -> copier les caractères entre crochets dans une nouvelle chaîne puis utiliser atoi() dessus
        char tmp[25];  // Buffer temporaire
        strncpy(tmp, operand + 1, strlen(operand) - 2); // [ ... '\0' ]
        tmp[strlen(operand) - 2] = '\0';
        int addr = atoi(tmp);

        // Accéder à la valeur stockée à cette adresse dans le segment de données ("DS")
        void* val = load(cpu->memory_handler, "DS", addr);

        if (!val) {
            printf("Adresse %d invalide ou non allouée dans le segment DS.\n", addr);
            return NULL;
        }

        return val;  // On retourne le pointeur vers la valeur
        
    }
}

void *register_indirect_addressing(CPU *cpu, const char *operand) {
    /* Traitement de l'adressage indirect par registre ("[AX]") 
    */

    // Vérifie si l’opérande est de la forme "[REG]" reg dans {AX, BX, CX, DX}
    int verif = matches("^\\[(AX|BX|CX|DX)\\]$", operand);
    
    if (!verif) {
        printf("L'opérande %s ne correspond pas au mode de l'adressage indirect par registre\n", operand);
        return NULL;
    }

    // Extrait le nom du registre
    char tmp[3];
    strncpy(tmp, operand + 1, 2);  // Copie 3 caractères après le premier crochet '['
    tmp[2] = '\0';

    void *val = hashmap_get(cpu->context, tmp);
    if (!val) {
        printf("Le registre %s n'est pas valide ou n'a pas été initialisé.\n", tmp);
        return NULL;
    }

    // Récupère la valeur contenue dans ce registre (ça devient l’adresse)
    int addresse = *((int *)val);

    // Accède à la mémoire à cette adresse, et renvoie un pointeur vers la valeur
    void* valeur = load(cpu->memory_handler, "DS", addresse);

    if (!valeur) {
        printf("Adresse %d invalide ou non allouée dans le segment DS.\n", addresse);
        return NULL;
    }

    return valeur;
}

void handle_MOV(CPU *cpu, void *src, void *dest) {
    /* Simule l'instruction MOV, copie la valeur pointée par src dans ce que pointe dest.
    Ce sont des pointeurs donc on modifie directement la mémoire.
    */

    if (src == NULL || dest == NULL) {
        printf("Erreur dans handle_MOV: pointeurs src ou dest sont NULL\n");
        return;
    }
    *(int *)dest = *(int *)src;
    printf("MOV - valeur copiée de %p vers %p\n", src, dest);
}

CPU* setup_test_environment(){
    // Initialiser le CPU
    CPU *cpu = cpu_init(1024);
    if (!cpu){
        printf("Error : CPU initialization failed\n");
        return NULL;
    }

    // Initialiser les registres avec des valeurs spécifiques
    int *ax = (int *)hashmap_get(cpu->context, "AX");
    int *bx = (int *)hashmap_get(cpu->context, "BX");
    int *cx = (int *)hashmap_get(cpu->context, "CX");
    int *dx = (int *)hashmap_get(cpu->context, "DX");

    *ax = 3;
    *bx = 0;
    *cx = 100;
    *dx = 0;

    // Créer et initialiser le segment de données
    if (!hashmap_get(cpu->memory_handler->allocated, "DS")){
        create_segment(cpu->memory_handler, "DS", 0, 20);

        // Initialiser le segment de données avec des valeurs de test
        for (int i = 0; i < 10; i++){
            int *value = (int *)malloc(sizeof(int));
            *value = i*10 + 5;
            store(cpu->memory_handler, "DS", i, value);
        }
    }
    printf("Test environment initialized.\n");
    return cpu;
}

void *resolve_addressing(CPU *cpu, const char *operand) {
    /*Résolution automatique de l’adressage
    Prend une chaîne opérande (ex: "BX", "[AX]", etc.)
    Tente successivement chaque mode d’adressage :
        immédiat,par registre,direct,indirect par registre
    Dès qu’un mode correspond, il appelle la bonne fonction et renvoie le pointeur
    */

    if (!operand){
        printf("Erreur : opérande NULL passé à resolve_addressing()\n");
        return NULL;
    }
    // Créer une copie de l'opérande pour le manipuler
    char operand_copy[256];
    strcpy(operand_copy, operand);
    
    // Appliquer le trim pour enlever les espaces
    trim(operand_copy);
    
    if (matches("^[0-9]+$", operand_copy)) {
        // Adressage immédiat 
        return immediate_addressing(cpu, operand_copy);
    }

    if (matches("^[A-Z]{2}$", operand_copy)) {
        // Adressage par registre 
        return register_addressing(cpu, operand_copy);
    }

    if (matches("^\\[[0-9]+\\]$", operand_copy)) {
        // Adressage direct par mémoire 
        return memory_direct_addressing(cpu, operand_copy);
    }
    if (matches("^\\[[A-Z]{2}:[A-Z]{2}\\]$", operand_copy)){
        // Adressage avec préfixe de segment explicite
        return segment_override_addressing(cpu, operand_copy);
    }
    if (matches("^\\[[A-Z]{2}\\]$", operand_copy)) {
        // Adressage indirect par registre 
        return register_indirect_addressing(cpu, operand_copy);
    }

    // Aucun ne correspond
    printf("l'opérande '%s' ne correspond à aucun mode d'adressage\n", operand_copy);
    return NULL;

}


/*--------------------------------------------------------------------------------------*/

char *trim(char *str) {
    /* Traitement des espaces, tabulations etc
    */

    // Supprimer les espaces, tabulations, retours ligne au début
    while (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r') {
        str++;
    }
    // Supprimer les espaces, tabulations, retours ligne à la fin
    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }
    return str;
}

int search_and_replace(char **str, HashMap *values) {
    /* Dans une chaîne de caractères (*str), remplacer chaque mot-clé (clé du hashmap) par sa valeur (valeur du hashmap)
    */

    if (!str || !*str || !values) return 0;
    int replaced = 0;
    char *input = *str;
    // Parcours de toutes les clés dans la table de hachage
    for (int i = 0; i < values->size; i++) {
        if (values->table[i].key && values->table[i].key != (void *)-1) {
            char *key = values->table[i].key;
            int value = (int)(long)values->table[i].value;

            // Recherche d'une occurrence du mot-clé dans la chaîne
            char *substr = strstr(input, key);
            if (substr) {
                // Construction de la chaîne de remplacement
                char replacement[64];
                snprintf(replacement, sizeof(replacement), "%d", value);

                // Calcul des longueurs
                int key_len = strlen(key);
                int repl_len = strlen(replacement);
                // int remain_len = strlen(substr + key_len);

                // Création d'une nouvelle chaîne avec la substitution
                char *new_str = (char *)malloc(strlen(input) - key_len + repl_len + 1);
                strncpy(new_str, input, substr - input);
                new_str[substr - input] = '\0';
                strcat(new_str, replacement);
                strcat(new_str, substr + key_len);

                // libération et Mise à jour de la chaîne d'entrée
                free(input);
                *str = new_str;
                input = new_str;

                replaced = 1;
            }
        }
    }
    // Nettoyage de la chaîne finale
    if (replaced) {
        char *trimmed = trim(input);
        if (trimmed != input) {
            memmove(input, trimmed, strlen(trimmed) + 1);
        }
    }

    return replaced;
}

int resolve_constants(ParserResult *result) {
    /* Remplace les noms de variables (dans le code) par leur adresse dans le segment de données, et les labels par leur adresse dans le code
    Renvoie 0 si échec : pas de modif, et sinon 1
    */

    if (!result || !result->code_instructions) return 0;

    // Parcourir toutes les instructions dans code_instructions de result 
    int modif = 0; // Indique si il y a eu modification
    for (int i = 0; i < result->code_count; i++) {
        Instruction* cour = result->code_instructions[i]; // Instruction courante
        // Pour chaque instruction : appeler searche_and_replace sur chaque champs de l'instruction -> mémoire puis les labels 
        // Noms de variables 
        if (search_and_replace(&(cour->operand1), result->memory_locations)) {
            modif = 1; 
        }
        if (search_and_replace(&(cour->operand2), result->memory_locations)) {
            modif = 1; 
        }
        // Noms des labels 
        if (search_and_replace(&(cour->operand1), result->labels)) {
            modif = 1; 
        }
        if (search_and_replace(&(cour->operand2), result->labels)) {
            modif = 1; 
        }
    }
    // On ne touche pas à mnemonic car contient nom de l'instruction 
    return modif; 
}

void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count) {
    /* Alloue et initialise le segment de codes (CS: code_segment)
    Instructions préalablement pré-traitées 
    */

    if (!cpu || !code_instructions) {
        return; 
    }

    MemoryHandler* mem = cpu->memory_handler; 

    // Recherche de la premiere adresse libre dans le memory_handler
    int cs_start = find_first_free_address(mem, code_count);
    if (cs_start == -1){
        printf("Pas d'espace mémoire trouvé pour allouer la mémoire nécessaire pour CS\n");
        return;
    }

    // Nouveau segment pour le code et son initialisation
    if (!create_segment(mem, "CS", cs_start, code_count)){
        printf("Erreur : impossible de créer le segment CS.\n");
        return;
    }

    // Récupère le segment alloué
    Segment *code_segment = hashmap_get(mem->allocated, "CS");
    if (!code_segment) {
        printf("Erreur : segment CS introuvable dans la table allocated.\n");
        return;
    }

    // Copie des instr dans la memoire 
    for (int i = 0; i < code_count; i++) {
        // Alloue et copie proprement chaque instruction
        Instruction *copy = malloc(sizeof(Instruction));
        if (!copy) continue;
        
        copy->mnemonic = strdup(code_instructions[i]->mnemonic);
        copy->operand1 = code_instructions[i]->operand1 ? strdup(code_instructions[i]->operand1) : NULL;
        copy->operand2 = code_instructions[i]->operand2 ? strdup(code_instructions[i]->operand2) : NULL;

        mem->memory[cs_start + i] = copy;
    }

    // Initialiser le registre IP à 0 dans le context 
    int *ip = hashmap_get(cpu->context, "IP");
    if (ip) {
        *ip = 0;
    }

}   

int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    /* Généralise la fonction handle MOV en permettant d’exécuter une instruction dans le CPU en fonction de son mnémonique
    Gérer différentes instructions machine :  MOV, ADD, CMP, JMP, JZ, JNZ, HALT, PUSH, POP, ALLOC, FREE

    MOV : récupérer la valeur de src, la mettre dans dest
    ADD : dest = dest + src
    CMP : calculer dst - src, puis : ZF = 1 si égalité, SF = 1 si résultat < 0
    JMP : IP = address
    JZ : si ZF == 1, alors sauter
    HALT : IP = code_size
    */

    // Vérification des arguments de la fonction
    if (!cpu || !instr) {
        return -1;  
    }

    int *IP = hashmap_get(cpu->context, "IP"); 
    char *mnemo = trim(instr->mnemonic); // Nettoyage du mnémonique de l'instruction

    if (strcmp(instr->mnemonic, "MOV") == 0) {
        // MOV dst, src : transfert de src vers dst
        handle_MOV(cpu, src, dest);

    } 
    else if (strcmp(instr->mnemonic, "ADD") == 0) {
        // ADD dst, src : additionne src et dst, puis stocke le résultat dans dst
        *((int *)dest) += *((int *)src);  // dst = dst + src
    } 
    else if (strcmp(instr->mnemonic, "CMP") == 0) {
        // CMP dst, src : effectue une soustraction logique dst - src
        int result = *((int *)dest) - *((int *)src);
        if (result == 0){
            int *zf = hashmap_get(cpu->context, "ZF");
            *zf = 1;
        } 
        else if (result < 0){
            int *sf = hashmap_get(cpu->context, "SF");
            *sf = 1;
        }
    } 
    // Ensuite  on utilise que dest car c'est l'adresse vers laquelle on veut sauter
    else if (strcmp(instr->mnemonic, "JMP") == 0) {
        // JMP address : change le flux d'exécution, IP <- address
        *IP = *((int *)dest);  

    } 
    else if (strcmp(instr->mnemonic, "JZ") == 0) {
        // JZ address : branchement conditionnel si ZF = 1, alors IP <- address
        int *zf = hashmap_get(cpu->context, "ZF");
        if (*zf == 1) {
            *IP = *((int *)dest);  
        }

    } 
    else if (strcmp(instr->mnemonic, "JNZ") == 0) {
        // JNZ address : branchement conditionnel si ZF = 0, alors IP <- address
        int *zf = hashmap_get(cpu->context, "ZF");
        if (*zf == 0) {
            *IP = *((int *)dest);  
        }
    } 
    else if (strcmp(instr->mnemonic, "HALT") == 0) {
        // HALT : termine l'exécution, IP <- fin du segment de code
        // Récupération du segment DS dans la table de hachage des segments alloués
        Segment *segment_code = (Segment*) hashmap_get(cpu->memory_handler->allocated, "CS");
        *IP = segment_code->start + segment_code->size;  // Fin de l'exécution du programme

    }
    else if (strcmp(instr->mnemonic, "PUSH") == 0) {
        int *val = NULL;
        if (dest) {     // Registre source car lorsqu'on va executer l'instruction avec execute_instruction le dest est le resolve_addressing de operand1
            val = (int *)dest;   // Si l'adresse source est valide
        } else {
            val = (int *)hashmap_get(cpu->context, "AX");  // Sinon, on prend AX par défaut
        }
        if (!val || push_value(cpu, *val) == -1) {  // On vérifie si on a bien un pointeur vers la valeur
            fprintf(stderr, "Erreur lors du PUSH\n");
            return -1;
        }
    }
    else if (strcmp(instr->mnemonic, "POP") == 0) {
        int val;
        if (pop_value(cpu, &val) == -1) {
            fprintf(stderr, "Erreur lors du POP\n");
            return -1;
        } else {
            int *reg = NULL;
            if (dest) {
                reg = (int *)dest;   // Le registre a été spécifiée
            } else {
                reg = (int *)hashmap_get(cpu->context, "AX");   // Sinon, on écrit dans AX
            }
            if (reg) {
                *reg = val;   // On stocke la valeur dans le registre cible
            } else {
                fprintf(stderr, "Erreur : registre destination introuvable pour POP\n");
                return -1;
            }
        }
    }
    else if (strcmp(mnemo, "ALLOC") == 0){
        // Allocation de l'extra segment
        return alloc_es_segment(cpu);
    }
    else if (strcmp(mnemo, "FREE") == 0){
        // Libération de l'extra segment
        return free_es_segment(cpu);
    }else {
        printf("Handle_instruction : Instruction non reconnue\n");
        return -1;  // Instruction non reconnue
    }

    // Mise à jour de la valeur de l'IP dans le context
    hashmap_insert(cpu->context, "IP", IP);

    return 0;  // succès
}

int execute_instruction(CPU *cpu, Instruction *instr) {
    /* Permet de résoudre les adresses des opérandes en fonction du type d’adressage, puis délègue l’exécution proprement dite à la fonction handle instruction
    */

    // Vérification des arguments de la fonction
    if (!cpu || !instr) {
        return 0; 
    }

    // Opérandes
    void *src = NULL;
    void *dest = NULL;
    
    if (instr->operand1){
        dest = resolve_addressing(cpu, instr->operand1);
    }
    if (instr->operand2){
        src = resolve_addressing(cpu, instr->operand2);
    }

    // Exécution de l'instruction 
    return handle_instruction(cpu, instr, src, dest);
}

Instruction* fetch_next_instruction(CPU *cpu) {
    /* Récupère l’instruction suivante dans le segment de codes et incrémente le pointeur d’instruction (IP)
    */

    // Vérification des arguments de la fonction
    if (!cpu || !cpu->context || !cpu->memory_handler || !cpu->memory_handler->allocated) {
        fprintf(stderr, "Erreur: Paramètres invalides\n");
        return NULL;
    }

    // Vérifier que le registre IP et le segment "CS" existent
    int *ip = hashmap_get(cpu->context, "IP");
    if (!ip) {
        fprintf(stderr, "Erreur: Registre IP n'existe pas \n");
        return NULL;
    }
    Segment *code_segment = (Segment *)hashmap_get(cpu->memory_handler->allocated, "CS");
    if (!code_segment) {
        fprintf(stderr, "Erreur: Segment de code (CS) n'existe pas \n");
        return NULL;
    }

    // L’IP est dans les limites valides
    if (*ip >= code_segment->start + code_segment->size) {
        fprintf(stderr, "Erreur: IP dépasse la taille du segment de code \n");
        return NULL;
    }

    // Charger l’instruction suivante depuis la mémoire 
    Instruction *instr_suiv = (Instruction *)(cpu->memory_handler->memory[code_segment->start + *ip]); // adresse de l'instr suivante 
    
    // Incrémenter le registre IP
    *ip += 1; // Pointer vers instr suiv

    return instr_suiv; 
}

int run_program(CPU *cpu) {
    /* Exécute un programme préalablement chargé dans le CPU en mode pas à pas (boucle d’exécution d’un programme avec affichage et contrôle utilisateur)
    NB : Pour une meilleure expérience, l’utilisateur doit pouvoir appuyer sur la touche ”Entrée” pour exécuter l’instruction suivante et sur ”q” pour quitter l’exécution.
    */

    // Vérification des arguments de la fonction
    if (!cpu) {
        fprintf(stderr, "Erreur: CPU \n");
        return -1;
    }

    // Afficher l’état initial du CPU (segment de données, registres)
    printf("État initial du CPU :\n");
    print_data_segment(cpu);

    // Afficher les registres (hashmap du CPU)
    printf("Registres :\n");
    print_hashmap(cpu->context);  // Afficher le contenu de la hashmap des registres

    /* Tant que le program n'est pas fini:  exécuter les instructions séquentiellement (en permettant à l’utilisateur de contrôler le déroulement),
     attendre une entrée utilisateur : Entrée = exécuter, q = quitter; Appeler fetch_next_instruction; Exécuter l’instruction */
    while (1) {
        printf("\nAppuyez sur Entrée pour exécuter la prochaine instruction ou 'q' pour quitter : ");
        char input = getchar();
        if (input == 'q') {
            printf("Exécution interrompue\n");
            break;
        }
        Instruction *instr = fetch_next_instruction(cpu);
        if (!instr) {
            printf("Fin du programme\n");
            break;
        }
        // Si l'opérande est NULL, on remplace par "(vide)"
        const char *op1 = instr->operand1 ? instr->operand1 : "(vide)";
        const char *op2 = instr->operand2 ? instr->operand2 : "(vide)";
        printf("Exécution de l'instruction : %s %s, %s\n",instr->mnemonic, op1, op2);
        execute_instruction(cpu, instr);
    }

    // Afficher l’état final du CPU à la fin de l’exécution
    printf("\nÉtat final du CPU :\n");
    print_data_segment(cpu);

    // Afficher les registres (hashmap du CPU)
    printf("Registres :\n");
    print_hashmap(cpu->context);  // Afficher le contenu de la hashmap des registres
    
    return 0; 
}

/*------------------------------------------------------------------------------------------------------------*/

int push_value(CPU *cpu, int value) {
    /* Empiler un élément, retourne -1 en cas d'erreur */

    // Vérification des arguments de la fonction
    if (!cpu || !cpu->context || !cpu->memory_handler) {
        fprintf(stderr, "Erreur: CPU \n");
        return -1;
    }

    // Vérifier que sp et segment ss existent 
    int *SP = hashmap_get(cpu->context, "SP");
    Segment *stack_segment = (Segment *)hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!SP || !stack_segment) {
        fprintf(stderr, "Erreur: Stack Pointer ou segment de pile introuvable.\n");
        return -1;
    }

    // Vérifier si la pile est pleine (cad SP dépasse le bas du segment de pile)
    if (*SP < stack_segment->start) {
        fprintf(stderr, "Erreur: Stack Overflow : la pile est pleine \n");
        return -1;
    }

    // Stocker la valeur dans la pile
    int *val = malloc(sizeof(int));
    *val = value;

    cpu->memory_handler->memory[*SP] = val;

    // Décrémente SP (empilement)
    *SP -= 1;   
    hashmap_insert(cpu->context, "SP", SP);

    return 0;
}

int pop_value(CPU* cpu, int *dest) {
    /* Dépile la pile , retourne -1 si erreur 
    dest sert a recevoir la val extraite de la pile 
    */

    // Vérification des arguments de la fonction
    if (!cpu || !cpu->context || !cpu->memory_handler || !dest) {
        fprintf(stderr, "Erreur: Paramètres invalides.\n");
        return -1;
    }

    // Vérifier que sp, bp et segment ss existent 
    int *SP = hashmap_get(cpu->context, "SP");
    int *BP = hashmap_get(cpu->context, "BP");
    Segment *stack_segment = (Segment *)hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!SP || !BP || !stack_segment) {
        fprintf(stderr, "Erreur: Stack Pointer, Base Pointer ou segment de pile n'existent pas \n");
        return -1;
    }

    // Si la pile est vide (Stack Underflow)
    if (*SP >= (stack_segment->start + stack_segment->size - 1)) {
        fprintf(stderr, "Erreur: Stack Underflow : la pile est vide \n");
        return -1;
    }

    // Déplacer SP vers l'adresse de l'élément au sommet de la pile
    *SP += 1;
    int *val = cpu->memory_handler->memory[*SP];
    if (!val){
        fprintf(stderr, "Erreur: valeur à dépiler introuvable (val est NULL).\n");
        return -1;
    }
    *dest = *val;  // Ce qu'on a enlevé
    free(val);
    cpu->memory_handler->memory[*SP] = NULL;
    hashmap_insert(cpu->context, "SP", SP);

    return 0;
}

/*------------------------------------------------------------------------------------------------------------*/

void *segment_override_addressing(CPU *cpu, const char *operand){
    /* Traitement de l'adressage avec préfixe de segment explicite
    */

    // Vérification que l'opérande correspond à l'adressage avec préfixe de segment explicite
    int verif = matches("^\\[[A-Z]{2}:[A-Z]{2}\\]$", operand);

    if (!verif){  // Si elle ne correspond pas 
        printf("L'opérande %s ne correspond pas au mode de l'adressage avec préfixe de segment explicite\n", operand);
        return NULL;
    }else{
        // Copie de l'operand pour le manipuler
        char operand_copy[20];
        strncpy(operand_copy, operand, sizeof(operand_copy));
        operand_copy[sizeof(operand_copy) - 1] = '\0';

        // Enlève les crochets
        char *inside = operand_copy + 1;
        inside[strlen(inside) - 1] = '\0';

        // Split à ":"
        char *segment_name = strtok(inside, ":");   // Récupération du segment 
        printf("SEG : %s\n", segment_name);
        char *registre_name = strtok(NULL, ":");    // Récupération du registre
        printf("REGISTRE : %s\n", registre_name);

        if (!segment_name || !registre_name) {
            printf("Erreur de format dans l'opérande segmentée.\n");
            return NULL;
        }

        // Récupérer le segment dans la table de hachage des segments alloués
        Segment *seg = hashmap_get(cpu->memory_handler->allocated, segment_name);
        if (!seg) {
            printf("Segment %s non trouvé.\n", segment_name);
            return NULL;
        }

        // Récupérer la valeur du registre dans le cpu->context
        int *valeur = hashmap_get(cpu->context, registre_name);
        if (!valeur) {
            printf("Registre %s non trouvé dans le contexte CPU.\n", registre_name);
            return NULL;
        }
        int addresse = seg->start + *valeur;

        // Vérifie que l'adresse est dans les limites de la mémoire
        if (addresse < seg->start || addresse >= seg->start + seg->size) {
            printf("Dépassement de segment : %s[%s] -> adresse %d hors limites.\n", segment_name, registre_name, addresse);
            return NULL;
        }

        // Accès à la mémoire globale via l'adresse calculée
        return cpu->memory_handler->memory[addresse];
    }
}

int find_free_address_strategy(MemoryHandler *handler, int size, int strategy){
    /* Permet de trouver le segment libre à utiliser selon la stratégie spécifiée (0, 1 ou 2).
    La fonction parcourt la liste des segments libres, applique la stratégie spécifiée, et retourne l’adresse de début du bloc à allouer 
    */

    // Vérification des arguments de la fonction
    if (!handler || size <= 0){
        printf("Erreur : le handler est vide\n");
        return -1;
    }
    Segment *current = handler->free_list;
    Segment *selected = NULL;

    if (strategy == 0){        // First Fit : Premier segment assez grand
        return find_first_free_address(handler, size);
    }
    else if (strategy == 1){   // Best Fit : Segment avec la taille la plus proche de size
        int best_surplus = -1; 
        while (current) {
            if (current->size >= size) {
                int surplus = current->size - size;    // On calcule à chaque fois la différence entre la taille du segment de free_list et notre size de segment qu'on veut allouer
                if (selected == NULL || surplus < best_surplus) {    // S'il est inférieur à notre best_surplus, alors on le garde
                    selected = current;
                    best_surplus = surplus;
                }
            }
            current = current->next;
        }
        if (selected) return selected->start;
    }
    else if (strategy == 2){   // Worst Fit : Le segment avec le plus grand espace mémoire libre
        int max_size = -1;
        while (current) {      // On parcourt la free_list pour déterminer quel est le segment avec la plus grande taille
            if (current->size >= size && current->size > max_size) {   
                max_size = current->size;
                selected = current;
            }
            current = current->next;
        }
        if (selected) return selected->start;
    }
    else{  // Numéro de stratégie invalide
        printf("Strategy %d n'existe pas\n", strategy);
        return -1;
    }
    return -1;
}

int alloc_es_segment(CPU *cpu){
    /* Alloue dynamiquement un segment ES avec différentes contraintes
    */

    // Vérification des arguments de la fonction
    if (!cpu){
        fprintf(stderr, "Erreur: CPU \n");
        return -1;
    }

    // Récupération des registres nécessaires à l'allocation de l'extra segment
    int *ax = hashmap_get(cpu->context, "AX");
    int *bx = hashmap_get(cpu->context, "BX");
    int *zf = hashmap_get(cpu->context, "ZF");
    int *es = hashmap_get(cpu->context, "ES");

    if (!ax || !bx || !es || !zf) return -1;    // Les registres n'ont pas été initialisés correctement

    int size = *ax;
    int strategy = *bx;
    int address = find_free_address_strategy(cpu->memory_handler, size, strategy);
    if (address == -1){    // Echec de la recherche d'un segment libre 
        *zf = 1;          // Echec de l'allocation du segment ES
        return *zf;
    }

    if (!create_segment(cpu->memory_handler, "ES", address, size)){
        printf("Echec de la création du segment ES qui commence à %d et a une taille de %d\n", address, size);
        *zf = 1;          // Echec de l'allocation du segment ES
        return *zf;
    }

    // Initialiser les valeurs de ce segment à zéro
    for (int i = 0; i < size; i++) {
        cpu->memory_handler->memory[address + i] = calloc(1, sizeof(int));    // Alloue et met à zéro les espaces mémoires correspondant à l'extra segment
    }

    // Enregistrer l’adresse de base de l’extra segment dans le registre ES.
    *es = address;
    hashmap_insert(cpu->context, "ES", es);

    *zf = 0; // Allocation réussie
    printf("Allocation de l'extra segment réussi\n");
    return *zf;
}

int free_es_segment(CPU *cpu){
    /* Libérer le segment ES avec différentes contraintes
    */

    // Vérification des arguments de la fonction
    if (!cpu || !cpu->memory_handler || !cpu->context) {
        printf("Erreur : CPU, memory handler ou context invalide.\n");
        return -1;
    }

    // Récupérer le registre ES
    int *es = hashmap_get(cpu->context, "ES");
    if (!es || *es == -1) {
        printf("Aucun segment ES à libérer (valeur = -1).\n");
        return -1;
    }

    int address = *es;
    MemoryHandler *handler = cpu->memory_handler;

    // Récupérer le segment associé dans la table de hachage des segments alloués
    Segment *segment = hashmap_get(handler->allocated, "ES");
    if (!segment) {
        printf("Segment ES non trouvé dans la table des segments alloués.\n");
        return -1;
    }

    // Libérer chaque valeur allouée dans le segment
    for (int i = 0; i < segment->size; i++) {
        int indice = address + i;
        if (handler->memory[indice]) {
            free(handler->memory[indice]);
            handler->memory[indice] = NULL;
        }
    }

    // Supprimer le segment de la table de hachage des segments alloués
    remove_segment(handler, "ES");

    // Réinitialiser le registre ES à -1
    *es = -1;

    return 0;
}