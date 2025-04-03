#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

int main() {
    // Initialisation du CPU avec une mémoire de 256 unités
    CPU *cpu = cpu_init(256);
    if (cpu == NULL) {
        printf("Échec de l'initialisation du CPU.\n");
        return 1;
    }

    // Parsing d'un fichier contenant les instructions (assurez-vous que "parser_exemple.txt" existe et soit bien formatté)
    ParserResult *PR = parse("parser_exemple.txt");
    if (PR == NULL) {
        printf("Erreur lors du parsing des instructions.\n");
        cpu_destroy(cpu);
        return 1;
    }

    // // Création des segments mémoire et test des fonctions store et load
    // int valeur1 = 42;
    // int valeur2 = 84;
    // int valeur3 = 128;

    // //Création d'un segment "code" avec 100 positions
    // if (create_segment(cpu->memory_handler, "code", 0, 100) == 0) {
    //     printf("Erreur lors de la création du segment 'code'.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }

    // // Stockage des valeurs dans le segment "code" à différentes positions
    // if (store(cpu->memory_handler, "code", 10, &valeur1) == NULL) {
    //     printf("Erreur lors du stockage de la valeur 42.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }
    // if (store(cpu->memory_handler, "code", 20, &valeur2) == NULL) {
    //     printf("Erreur lors du stockage de la valeur 84.\n");
    //     cpu_destroy(cpu);
    //     free_parser_PR(PR);
    //     return 1;
    // }
    // if (store(cpu->memory_handler, "code", 30, &valeur3) == NULL) {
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

    // Test de la fonction allocate_variables
    allocate_variables(cpu, PR->data_instructions, PR->data_count);

    // Tester le stockage des données allouées dans DS (vérifier si DS existe dans la mémoire)
    char *segment_name = "DS";
    for (int j = 0; j < 6; j++) {
        int *data = load(cpu->memory_handler, segment_name, j);
        if (data != NULL) {
            printf("Data à la position %d dans DS: %d\n", j, *data);
        }
    }       
    
    // Libération des ressources
    remove_segment(cpu->memory_handler, "DS");

    cpu_destroy(cpu);
    free_parser_PR(PR);
    
    return 0;
}
