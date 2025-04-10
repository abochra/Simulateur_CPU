#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main() {
    // Initialisation du CPU 
    CPU *cpu = setup_test_environment();
    if (cpu == NULL) {
        printf("Échec de l'initialisation du CPU.\n");
        return 1;
    }

    // Parsing d'un fichier contenant les instructions 
    ParserResult *PR = parse("parser_exemple.txt");
    if (PR == NULL) {
        printf("Erreur lors du parsing des instructions.\n");
        cpu_destroy(cpu);
        return 1;
    }

    // // Création des segments mémoire et test des fonctions store et load
    // int *valeur1 = malloc(sizeof(int));
    // *valeur1 = 42;
    // int *valeur2 = malloc(sizeof(int));
    // *valeur2 = 84;
    // int *valeur3 = malloc(sizeof(int));
    // *valeur3 = 128;

    // //Création d'un segment "code"
    // if (create_segment(cpu->memory_handler, "code", 150, 85) == 0) {
    //     printf("Erreur lors de la création du segment 'code'.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }

    // // Stockage des valeurs dans le segment "code" à différentes positions
    // if (store(cpu->memory_handler, "code", 10, valeur1) == NULL) {
    //     printf("Erreur lors du stockage de la valeur 42.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }
    // if (store(cpu->memory_handler, "code", 20, valeur2) == NULL) {
    //     printf("Erreur lors du stockage de la valeur 84.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }
    // if (store(cpu->memory_handler, "code", 30, valeur3) == NULL) {
    //     printf("Erreur lors du stockage de la valeur 128.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }

    // // Chargement des valeurs depuis le segment "code"
    // int *loaded_value1 = load(cpu->memory_handler, "code", 10);
    // int *loaded_value2 = load(cpu->memory_handler, "code", 20);
    // int *loaded_value3 = load(cpu->memory_handler, "code", 30);

    // if (loaded_value1 == NULL || loaded_value2 == NULL || loaded_value3 == NULL) {
    //     printf("Erreur lors du chargement des valeurs.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }

    // printf("Valeur 1 chargée : %d\n", *loaded_value1);  // Devrait afficher 42
    // printf("Valeur 2 chargée : %d\n", *loaded_value2);  // Devrait afficher 84
    // printf("Valeur 3 chargée : %d\n", *loaded_value3);  // Devrait afficher 128

    resolve_constants(PR);
    // Affiche le segment de données DS     
    print_data_segment(cpu);

    // Test de la fonction d'adressage immédiat
    int *val = immediate_addressing(cpu, "42");
    int *reg1 = register_addressing(cpu, "CX");
    int *reg2 = register_addressing(cpu, "IP");
    int *val_d = memory_direct_addressing(cpu, "[2]");
    int *reg_ind = register_indirect_addressing(cpu, "[AX]");
    int *mystere = resolve_addressing(cpu, "[9]");

    handle_MOV(cpu, val, reg1);
    allocate_code_segment(cpu, PR->code_instructions, PR->code_count);
    // Libération des ressources
    remove_segment(cpu->memory_handler, "code");
    remove_segment(cpu->memory_handler, "DS");
    cpu_destroy(cpu);
    free_parser_PR(PR);
    free(val);
    
    return 0;
}
